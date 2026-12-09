// SPDX-License-Identifier: LGPL-3.0-or-later
#include "checkpoint_codec.h"
#include "docx_files.h"
#include "../docx/fixtures.h"
using typelior_test::package;
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>

using namespace turjan;
using namespace typelior;
namespace fs = std::filesystem;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <class Exception, class Action>
void rejects(Action action, const char* message) {
    try { action(); }
    catch (const Exception&) { return; }
    throw std::runtime_error(message);
}

std::string read_text(const fs::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

void write_text(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

// Synthetic content through the public editing API only. The trailing paragraph
// keeps the body from ending in a table, which Word-style packages normalize.
std::shared_ptr<Document> sample_document() {
    auto document = std::make_shared<Document>();
    document->edit("Sample", [](Edit& edit) {
        edit.insert({1, 0}, "Caf\xC3\xA9 \xE4\xB8\x96\xE7\x95\x8C");
        CharacterFormatPatch bold;
        bold.bold = true;
        edit.format_characters(1, 0, 5, bold); // "Café" is five UTF-8 bytes.
        const auto table = edit.insert_table(body_story, 1, 2, 2);
        const auto cells = find_table(edit.state(), table).cells;
        edit.insert({find_story(edit.state(), cells.front()).blocks.front().id, 0}, "Cell");
        edit.append_paragraph("After");
    });
    return document;
}

// Compare in reading order, so registry order and identities do not matter.
std::string flatten(const DocumentState& state, StoryId story) {
    std::string text;
    for (const auto& block : find_story(state, story).blocks) {
        if (block.kind == BlockKind::paragraph) {
            text += find_paragraph(state, block.id).text + "|";
            continue;
        }
        text += "[";
        for (const auto cell : find_table(state, block.id).cells) text += flatten(state, cell) + ";";
        text += "]";
    }
    return text;
}

std::string body_text(const Document& document) {
    return flatten(*document.snapshot(), body_story);
}

void write_open_roundtrip(const fs::path& folder) {
    const auto source = sample_document();
    const auto file = folder / "sample.docx";
    const auto saved = save_docx(*source, file, [](const auto&) { return false; });
    require(saved.has_value(), "Strict save was refused");
    require(fs::exists(file) && !fs::exists(folder / "sample.docx.typelior-tmp"), "Save left a temporary file");

    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Working draft"); edit.append_paragraph("Second"); });
    auto selection = live.track({{{2, 3}}, {{2, 3}}});
    const auto opened = open_docx(live, file, [](const auto&) { return false; });
    require(opened.has_value(), "Strict open was refused");
    require(body_text(live) == body_text(*source), "Opened text differs from the saved document");
    require(live.snapshot()->tables.size() == 1, "Table was lost");
    require(live.undo_label() == "Open DOCX", "Open is not one history entry");
    require(live.undo(), "Open is not undoable");
    require(body_text(live) == "Working draft|Second|", "Undo restored the wrong text");
    require(selection.value().first.position.paragraph == 2 && selection.value().first.position.byte_offset == 3,
            "Undo lost the selection");
    live.redo();
    require(body_text(live) == body_text(*source), "Redo lost the opened document");

    // The opened state must survive the recovery codec, including its ID frontier.
    const auto encoded = encode_checkpoint(live.checkpoint());
    const auto decoded = decode_checkpoint(encoded);
    Document restored(decoded);
    require(body_text(restored) == body_text(live) && decoded.next_id == live.checkpoint().next_id,
            "Recovery codec changed the opened document");
}

void unsupported_policy(const fs::path& folder) {
    const auto numbered = folder / "numbered.docx";
    const auto bytes = package("<w:p><w:pPr><w:numPr/></w:pPr><w:r><w:t>Item</w:t></w:r></w:p>");
    write_text(numbered, std::string(bytes.begin(), bytes.end()));

    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Keep me"); });
    const auto before = live.snapshot();
    std::size_t asked = 0;
    const auto declined = open_docx(live, numbered, [&](const std::vector<DocxIssue>& issues) {
        ++asked;
        require(!describe_issues(issues, DocxIssueKind::unsupported).empty(), "Report has no unsupported lines");
        return false;
    });
    require(asked == 1 && !declined && live.snapshot() == before && live.undo_label() == "Working",
            "A declined open changed the document or history");
    const auto accepted = open_docx(live, numbered, [](const auto&) { return true; });
    require(accepted && !accepted->empty() && body_text(live) == "Item|", "Approved omissions were not applied");

    Document unsupported;
    unsupported.edit("Field", [](Edit& edit) { edit.add_field(FieldKind::page, {{1, 0}}); });
    const auto target = folder / "field.docx";
    const auto refused = save_docx(unsupported, target, [](const auto&) { return false; });
    require(!refused && !fs::exists(target), "A declined save wrote a file");
    const auto forced = save_docx(unsupported, target, [](const auto&) { return true; });
    require(forced && fs::exists(target), "An approved save did not write the file");

    // Approval may run nested host callbacks. A stale snapshot must never replace
    // the destination or be reported by the host as the current saved revision.
    const auto saved_bytes = read_text(target);
    rejects<RevisionConflict>([&] {
        save_docx(unsupported, target, [&](const auto&) {
            unsupported.edit("Typing during approval", [](Edit& edit) { edit.insert({1, 0}, "Newer text"); });
            return true;
        });
    }, "Save accepted a changed document after modal approval");
    require(read_text(target) == saved_bytes, "Stale save replaced the existing destination");
    require(body_text(unsupported) == "Newer text|", "Save conflict lost the newer edit");
}

void failures_leave_things_intact(const fs::path& folder) {
    Document live;
    live.edit("Working", [](Edit& edit) { edit.insert({1, 0}, "Keep me"); });
    const auto before = live.snapshot();
    const auto garbage = folder / "garbage.docx";
    write_text(garbage, "This is not a ZIP package");
    rejects<std::invalid_argument>([&] { open_docx(live, garbage, [](const auto&) { return true; }); },
                                   "Garbage was accepted");
    rejects<std::runtime_error>([&] { open_docx(live, folder / "missing.docx", [](const auto&) { return true; }); },
                                "A missing file was accepted");
    rejects<std::runtime_error>([&] {
        open_docx(live, folder / "sample.docx", [](const auto&) { return true; },
                  [](const Snapshot&) { throw std::runtime_error("No font resources"); });
    }, "A failing prepare hook did not abort the open");
    require(live.snapshot() == before && live.undo_label() == "Working", "A failed open changed the document");

    const auto oversized = folder / "oversized.docx";
    { std::ofstream(oversized, std::ios::binary) << 'x'; }
    fs::resize_file(oversized, 64ull * 1024 * 1024 + 1);
    rejects<std::runtime_error>([&] { read_docx_file(oversized); }, "An oversized file was read");
    fs::remove(oversized);

    // A blocked temporary path makes the write fail before the destination is touched.
    const auto destination = folder / "existing.docx";
    write_text(destination, "previous content");
    fs::create_directory(folder / "existing.docx.typelior-tmp");
    const auto document = sample_document();
    rejects<std::runtime_error>([&] { save_docx(*document, destination, [](const auto&) { return false; }); },
                                "A blocked write succeeded");
    require(read_text(destination) == "previous content", "A failed save damaged the destination");
    fs::remove(folder / "existing.docx.typelior-tmp");

    save_docx(*document, destination, [](const auto&) { return false; });
    require(read_text(destination).substr(0, 2) == "PK" && !fs::exists(folder / "existing.docx.typelior-tmp"),
            "Save did not replace the existing file atomically");
}

// Outline semantics survive inheritance, DOCX, recovery, ordinary edits and Undo.
void outline_roundtrip(const fs::path& folder) {
    Document document; StyleId base=0,child=0; ParagraphId paragraph=0;
    document.edit("Outline definitions",[&](Edit& edit) {
        NamedStyle heading; heading.name="Outline heading"; heading.layout.outline_level=0;
        base=edit.add_named_style(heading);
        NamedStyle derived; derived.name="Inherited heading"; derived.based_on=base;
        child=edit.add_named_style(derived); edit.apply_named_style(1,child);
        edit.insert({1,0},"Heading text"); paragraph=edit.append_paragraph("Body text");
        auto style=find_paragraph(edit.state(),paragraph).style; style.layout.outline_level=9; edit.set_style(paragraph,style);
    });
    require(resolve_named_style(*document.snapshot(),child).layout.outline_level==0,"Outline base inheritance failed");
    auto encoded=encode_checkpoint(document.checkpoint());
    Document restored(decode_checkpoint(encoded));
    require(restored.snapshot()->styles==document.snapshot()->styles && find_paragraph(*restored.snapshot(),1).style==find_paragraph(*document.snapshot(),1).style,"Recovery lost outline levels");
    require(encode_checkpoint(restored.checkpoint())==encoded,"Outline checkpoint was not stable");
    document.edit("Explicit body override",[&](Edit& edit) { auto style=find_named_style(edit.state(),child); style.layout.outline_level=9; edit.update_named_style(style); });
    require(find_paragraph(*document.snapshot(),1).style.layout.outline_level==9,"Explicit body outline did not override heading");
    save_docx(document,folder/"body-outline.docx",[](const auto&) { return false; });
    const auto body=import_docx(read_docx_file(folder/"body-outline.docx"));
    require(body.checkpoint.state->paragraphs.front()->style.layout.outline_level==9,"DOCX lost explicit body-style outline");
    document.undo(); require(find_paragraph(*document.snapshot(),1).style.layout.outline_level==0,"Outline Undo lost inheritance");
    save_docx(document,folder/"outlines.docx",[](const auto&) { return false; });
    const auto imported=import_docx(read_docx_file(folder/"outlines.docx"));
    require(imported.checkpoint.state->paragraphs.front()->style.layout.outline_level==0,"DOCX lost heading outline");
    Document direct(imported.checkpoint);
    direct.edit("Direct body outline",[](Edit& edit) {
        const auto id=edit.state().paragraphs.front()->id; auto style=find_paragraph(edit.state(),id).style;
        style.layout.outline_level=9; style.layout_origin=StyleOrigin::direct; edit.set_style(id,style);
    });
    const auto direct_import=import_docx(export_docx(direct.snapshot()).bytes);
    require(direct_import.checkpoint.state->paragraphs.front()->style.layout.outline_level==9,"DOCX body override inherited the heading again");
    const auto before=document.snapshot();
    rejects<std::invalid_argument>([&] { document.edit("Invalid outline",[](Edit& edit) { auto style=find_paragraph(edit.state(),1).style; style.layout.outline_level=10; edit.set_style(1,style); }); },"Invalid outline accepted");
    require(document.snapshot()==before,"Invalid outline changed source");
    // Future/invalid outline payload rejects before any validated document escapes.
    encoded.back()=255;
    rejects<std::invalid_argument>([&] { (void)decode_checkpoint(encoded); },"Malformed outline recovery accepted");
}

// Signed side indents retain their exact twips through history, file mappings
// and recovery; spacing itself remains nonnegative and malformed data rejects.
void signed_indents(const fs::path& folder) {
    const auto input=package("<w:p><w:pPr><w:ind w:start=\"-142\" w:end=\"-284\" w:hanging=\"72\"/></w:pPr><w:r><w:t>Margin text</w:t></w:r></w:p>");
    const auto imported=import_docx(input);
    require(imported.issues.empty(),"Signed paragraph indents still reported a loss");
    Document document(imported.checkpoint);
    const auto check=[](const DocumentState& state) {
        const auto& layout=state.paragraphs.front()->style.layout;
        require(layout.left_indent==-142 && layout.right_indent==-284 && layout.first_line_indent==-72,"Signed paragraph indents changed");
    };
    check(*document.snapshot());
    const auto encoded=encode_checkpoint(document.checkpoint());
    check(*decode_checkpoint(encoded).state);
    save_docx(document,folder/"signed-indents.docx",[](const auto&) { return false; });
    check(*import_docx(read_docx_file(folder/"signed-indents.docx")).checkpoint.state);
    document.edit("Change signed indent",[](Edit& edit) { auto style=find_paragraph(edit.state(),edit.state().paragraphs.front()->id).style; style.layout.left_indent=0; edit.set_style(edit.state().paragraphs.front()->id,style); });
    document.undo(); check(*document.snapshot());
    rejects<std::invalid_argument>([&] { document.edit("Invalid spacing",[](Edit& edit) { auto style=edit.state().paragraphs.front()->style; style.layout.space_before=-1; edit.set_style(edit.state().paragraphs.front()->id,style); }); },"Negative spacing was accepted with signed indents");
}

// A user-readable report keeps exact occurrence counts and unknown diagnostics;
// translations are optional and have no dependency on a GUI or the engine model.
void readable_reports() {
    const std::vector<DocxIssue> issues{
        {DocxIssueKind::unsupported,"contextual-spacing","word/styles.xml","Same-style paragraph spacing"},
        {DocxIssueKind::unsupported,"inline-feature","word/document.xml","w:endnoteReference"},
        {DocxIssueKind::unsupported,"inline-feature","word/document.xml","w:hyperlink"},
        {DocxIssueKind::unsupported,"unsupported-property","word/document.xml","w14:ligatures"},
        {DocxIssueKind::unsupported,"unsupported-property","word/document.xml","w:headerReference"},
        {DocxIssueKind::unsupported,"unsupported-property","word/document.xml","w:numPr"},
        {DocxIssueKind::unsupported,"multiple-columns","word/document.xml","Multiple text columns"},
        {DocxIssueKind::unsupported,"future-feature","word/document.xml","unchanged detail"}
    };
    const auto report=describe_issues(issues,DocxIssueKind::unsupported);
    for(const auto text:{"Inline document elements (2 x)","Hyperlink targets","Endnote references","OpenType ligature settings","Page headers","Bullets and numbering","Page text columns","future-feature (1 x): unchanged detail"})
        require(report.find(text)!=std::string::npos,"Readable DOCX report lost a feature/count/fallback");
    const auto translated=describe_issues(issues,DocxIssueKind::unsupported,[](std::string_view id) { return "Translated: "+std::string(id); });
    require(translated.find("Translated: Hyperlink targets")!=std::string::npos && translated.find("[inline-feature]")!=std::string::npos,"Report did not translate readable IDs or retain technical codes");
    require(translated.find("future-feature (1 x): unchanged detail")!=std::string::npos,"Report translated unknown source diagnostics");
    require(describe_issues(issues,DocxIssueKind::information).empty(),"Report mixed issue severities");
}

// Contextual spacing is authored state, independent of stored before/after amounts.
void contextual_roundtrip(const fs::path& folder) {
    Document document; StyleId base=0,child=0; ParagraphId second=0;
    Document plain;
    plain.edit("Ordinary style",[](Edit& edit) { NamedStyle s;s.name="Ordinary";const auto id=edit.add_named_style(s);edit.apply_named_style(1,id); });
    const auto ordinary=import_docx(export_docx(plain.snapshot()).bytes);
    for(const auto& definition:ordinary.checkpoint.state->styles)
        require(!definition.layout.contextual_spacing,"Importer manufactured an authored contextual false");
    const auto legacy=encode_checkpoint(document.checkpoint());
    Document legacy_copy(decode_checkpoint(legacy));
    require(encode_checkpoint(legacy_copy.checkpoint())==legacy,"Legacy recovery bytes changed without contextual spacing");
    document.edit("Contextual inheritance",[&](Edit& edit) {
        NamedStyle a; a.name="Spacing base"; a.layout.contextual_spacing=true;
        a.layout.space_before=240; a.layout.space_after=200; base=edit.add_named_style(a);
        NamedStyle b; b.name="Spacing child"; b.based_on=base; b.layout.contextual_spacing=false;
        child=edit.add_named_style(b); edit.apply_named_style(1,base); edit.insert({1,0},"First");
        second=edit.append_paragraph("Second"); edit.apply_named_style(second,child);
    });
    require(resolve_named_style(*document.snapshot(),base).layout.contextual_spacing && !resolve_named_style(*document.snapshot(),child).layout.contextual_spacing,"Explicit false did not override inherited contextual spacing");
    auto payload=encode_checkpoint(document.checkpoint()); Document recovered(decode_checkpoint(payload));
    require(encode_checkpoint(recovered.checkpoint())==payload,"Contextual recovery did not roundtrip exactly");
    save_docx(document,folder/"contextual.docx",[](const auto&) { return false; });
    const auto imported=import_docx(read_docx_file(folder/"contextual.docx"));
    require(imported.issues.empty(),"Supported contextual spacing still reported a loss");
    require(imported.checkpoint.state->paragraphs[0]->style.layout.contextual_spacing && !imported.checkpoint.state->paragraphs[1]->style.layout.contextual_spacing,"DOCX lost contextual true/false");
    document.edit("Inherited child",[&](Edit& edit) { auto b=find_named_style(edit.state(),child); b.layout.contextual_spacing.reset(); edit.update_named_style(b); });
    require(find_paragraph(*document.snapshot(),second).style.layout.contextual_spacing,"Absent child did not inherit contextual true");
    document.undo(); require(!find_paragraph(*document.snapshot(),second).style.layout.contextual_spacing,"Contextual Undo lost explicit false");
    document.edit("Direct false",[](Edit& edit) { auto s=find_paragraph(edit.state(),1).style; s.layout.contextual_spacing=false; s.layout_origin=StyleOrigin::direct; edit.set_style(1,s); });
    const auto direct=import_docx(export_docx(document.snapshot()).bytes);
    require(!direct.checkpoint.state->paragraphs[0]->style.layout.contextual_spacing,"Direct false inherited true after DOCX reopen");
    payload.back()=2;
    rejects<std::invalid_argument>([&] { (void)decode_checkpoint(payload); },"Invalid contextual recovery flag accepted");
}

// Link targets are independent of visible style and survive text edits/recovery.
void hyperlink_roundtrip(const fs::path& folder) {
    Document d;d.edit("Mail links",[](Edit& e) {
        e.insert({1,0},"Mail first and second");e.set_hyperlink(1,5,10,"mailto:first@example.invalid","First mail");
        e.set_hyperlink(1,15,21,"mailto:second@example.invalid");
        CharacterFormatPatch format;format.underline=TextLine::single;format.color=0x0000ff;e.format_characters(1,5,7,format);
    });
    const auto payload=encode_checkpoint(d.checkpoint());Document recovered(decode_checkpoint(payload));
    require(encode_checkpoint(recovered.checkpoint())==payload,"Link recovery bytes changed");
    save_docx(d,folder/"links.docx",[](const auto&) {return false;});
    const auto result=import_docx(read_docx_file(folder/"links.docx"));require(result.issues.empty(),"Supported mail link was reported as loss");
    require(result.checkpoint.state->paragraphs[0]->hyperlinks==find_paragraph(*d.snapshot(),1).hyperlinks,"DOCX lost link targets/ranges/tooltips");
    d.edit("Inside link",[](Edit& e) {e.insert({1,8},"x");});d.undo();
    require(find_paragraph(*d.snapshot(),1).hyperlinks==result.checkpoint.state->paragraphs[0]->hyperlinks,"Link edit Undo lost target");
    auto truncated=payload;truncated.pop_back();rejects<std::invalid_argument>([&] {(void)decode_checkpoint(truncated);},"Truncated link recovery accepted");
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::invalid_argument("Usage: typelior-docx-workflow OUTPUT_DIR");
        const fs::path folder = fs::path(argv[1]);
        fs::remove_all(folder);
        fs::create_directories(folder);
        write_open_roundtrip(folder);
        outline_roundtrip(folder);
        signed_indents(folder);
        contextual_roundtrip(folder);
        hyperlink_roundtrip(folder);
        readable_reports();
        unsupported_policy(folder);
        failures_leave_things_intact(folder);
        std::cout << "PASS DOCX open/save workflow: undo, recovery codec, omissions, atomic save and failures\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
