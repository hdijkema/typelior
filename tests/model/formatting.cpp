// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/formatting.h"
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
using namespace typelior;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool failed = false; try { action(); } catch (const std::invalid_argument&) { failed = true; }
    require(failed, "Invalid formatting was accepted");
}
}

// Qualify application formatting policy without widgets, fonts or persistent IO.
int main() {
    try {
        auto document = std::make_shared<Document>();
        TextEditor editor(document), other(document);
        editor.insert("cafe\xCC\x81\nsecond\nthird");
        const auto blocks = find_story(*document->snapshot(), body_story).blocks;
        const auto second = blocks[1].id, third = blocks[2].id;
        const TextRange range{{{1, 2}}, {{third, 0}}};
        const TextRange reversed{range.last, range.first};
        require(paragraph_targets(document->snapshot(), range) == std::vector<ParagraphId>{1, second} &&
            paragraph_targets(document->snapshot(), reversed) == paragraph_targets(document->snapshot(), range), "Half-open/reversed paragraph targets are wrong");
        rejects([&] { (void)paragraph_targets(document->snapshot(), {{{1, 5}}, {{1, 5}}}); });
        rejects([&] { (void)paragraph_targets(document->snapshot(), {{{1, 99}}, {{1, 99}}}); });
        other.select({{{second, 0}}, {{second, 6}}});
        auto bookmark = BookmarkId{};
        document->edit("Reference", [&](Edit& edit) { bookmark = edit.add_bookmark("text", other.selection()); });
        const auto original = document->snapshot();
        ParagraphFormatPatch patch; patch.family = "Liberation Sans"; patch.size = 290; patch.bold = true; patch.before = 120;
        apply_format(*document, range, patch);
        auto summary = paragraph_format(document->snapshot(), range);
        require(summary.count == 2 && summary.family == "Liberation Sans" && summary.size == 290 && summary.bold == true && summary.before == 120,
            "Format patch did not reach all touched paragraphs");
        require(find_paragraph(*document->snapshot(), third).style == find_paragraph(*original, third).style && other.selected_text() == "second" &&
            document->snapshot()->bookmarks[0].id == bookmark, "Formatting changed excluded text, references or other view selection");
        document->undo();
        require(find_paragraph(*document->snapshot(), 1).style == find_paragraph(*original, 1).style &&
            find_paragraph(*document->snapshot(), second).style == find_paragraph(*original, second).style, "Formatting did not undo atomically");
        ParagraphFormatPatch one; one.size = 360; one.bold = true;
        apply_format(*document, {{{second, 0}}, {{second, 0}}}, one);
        summary = paragraph_format(document->snapshot(), {{{1, 0}}, {{third, 1}}});
        require(!summary.size && !summary.bold && summary.family == "Liberation Serif", "Mixed state was replaced by a later paragraph value");
        const auto unchanged = document->snapshot();
        ParagraphFormatPatch invalid; invalid.before = -1;
        rejects([&] { apply_format(*document, range, invalid); });
        require(document->snapshot() == unchanged, "Invalid format patch published partial state");
        apply_format(*document, range, {});
        require(document->snapshot() == unchanged, "Empty format patch added a revision");
        ParagraphFormatPatch context; context.contextual_spacing=true;
        apply_format(*document,range,context);
        require(paragraph_format(document->snapshot(),range).contextual_spacing==true && !paragraph_format(document->snapshot(),{{{1,0}},{{third,1}}}).contextual_spacing,"Contextual mixed query lost state");
        context.contextual_spacing=false; apply_format(*document,range,context);
        require(paragraph_format(document->snapshot(),range).contextual_spacing==false,"Explicit contextual false treated as absent");
        document->undo(); document->undo();
        ParagraphFormatPatch flow; flow.page_break_before=true; flow.tabs=std::vector<Twips>{720,1440};
        apply_format(*document,range,flow);
        summary=paragraph_format(document->snapshot(),range);
        require(summary.page_break_before==true && summary.tabs==flow.tabs,"Paragraph flow/tabs did not reach all targets");
        require(!paragraph_format(document->snapshot(),{{{1,0}},{{third,1}}}).page_break_before &&
                !paragraph_format(document->snapshot(),{{{1,0}},{{third,1}}}).tabs,"Mixed paragraph flow/tabs lost absence");
        document->undo();
        require(find_paragraph(*document->snapshot(),1).style==find_paragraph(*unchanged,1).style &&
                find_paragraph(*document->snapshot(),second).style==find_paragraph(*unchanged,second).style,
                "Paragraph flow/tabs undo did not restore exact layouts");
        flow.page_break_before=false; flow.tabs=std::vector<Twips>{}; apply_format(*document,range,flow);
        require(paragraph_format(document->snapshot(),range).page_break_before==false &&
                paragraph_format(document->snapshot(),range).tabs==std::optional<std::vector<Twips>>{{}},"Explicit false/empty paragraph values were treated as absent");
        document->edit("Explicit page break", [&](Edit& edit) {
            auto style = find_paragraph(edit.state(), second).style; style.layout.page_break_before = true; edit.set_style(second, style);
        });
        apply_preset(*document, range, ParagraphPreset::heading1);
        require(find_paragraph(*document->snapshot(), 1).style.name == "Heading 1" &&
            find_paragraph(*document->snapshot(), second).style.layout.page_break_before &&
            !find_paragraph(*document->snapshot(), 1).style.layout.page_break_before &&
            find_paragraph(*document->snapshot(), 1).style.character_origin == StyleOrigin::named_style, "Preset lost identity/provenance or explicit page break");
        change_indent(*document, range, 360); change_indent(*document, range, -720);
        const auto zero_indent = document->snapshot(); change_indent(*document, range, -360);
        require(document->snapshot() == zero_indent && find_paragraph(*zero_indent, 1).style.layout.left_indent == 0, "Indent clamp published a no-op");
        ParagraphFormatPatch signed_patch; signed_patch.left=-142; signed_patch.right=-284;
        apply_format(*document,range,signed_patch);
        const auto signed_state=document->snapshot(); change_indent(*document,range,-240);
        require(document->snapshot()==signed_state,"Outdent toolbar moved a negative margin in the wrong direction");
        change_indent(*document,range,240);
        require(find_paragraph(*document->snapshot(),1).style.layout.left_indent==98,"Indent toolbar did not move a signed margin inward");
        document->undo(); document->undo();
        require(parse_points("14,5") == 290 && parse_points(" -12.25 ") == -245 && !parse_points("  ") && point_text(290) == "14.5" && point_text({}).empty(),
            "Point parsing/formatting lost decimal or mixed semantics");
        for (auto bad : {"1,2.3", "nan", "inf", "12 pt", "1e999", "999999999999999999999"}) rejects([&] { (void)parse_points(bad); });
        auto table = ObjectId{};
        document->edit("Cell formatting", [&](Edit& edit) { table = edit.insert_table(body_story, 1, 1, 2); });
        const auto cells = find_table(*document->snapshot(), table).cells;
        const auto a = find_story(*document->snapshot(), cells[0]).blocks[0].id;
        const auto b = find_story(*document->snapshot(), cells[1]).blocks[0].id;
        apply_preset(*document, {{{a, 0}}, {{a, 0}}}, ParagraphPreset::quote);
        require(find_paragraph(*document->snapshot(), a).style.name == "Quote", "Preset could not format a table cell");
        const auto before_flow=document->snapshot(); flow.page_break_before=true;
        rejects([&] { apply_format(*document,{{{a,0}},{{a,0}}},flow); });
        require(document->snapshot()==before_flow,"Unsupported cell page break published a partial command");
        rejects([&] { (void)paragraph_targets(document->snapshot(), {{{a, 0}}, {{b, 0}}}); });
        rejects([&] { (void)paragraph_targets(document->snapshot(), {{{1, 0}}, {{third, 1}}}); });
        Document recovered(document->checkpoint());
        require(find_paragraph(*recovered.snapshot(), a).style == find_paragraph(*document->snapshot(), a).style, "Resolved formatting did not survive checkpoint import");
        // The application ribbon queries note paragraphs through this policy,
        // independently of the widget's own text-editing story admission.
        Document notes;std::vector<ParagraphId> starts,ends;
        notes.edit("Formatting notes",[&](Edit& edit) {
            for(auto kind:{AnchoredKind::footnote,AnchoredKind::endnote}) {
                const auto note=edit.insert_note({1,0},kind);const auto story=find_object(edit.state(),note).content;
                const auto p=find_story(edit.state(),story).blocks.front().id;edit.insert({p,0},"First");
                starts.push_back(p);ends.push_back(edit.append_paragraph(story,"Second"));
            }
        });
        const auto body_style=find_paragraph(*notes.snapshot(),1).style;
        for(std::size_t n=0;n<starts.size();++n) {
            const TextRange note_range{{{starts[n],1}},{{ends[n],0}}};
            require(paragraph_targets(notes.snapshot(),note_range)==std::vector<ParagraphId>{starts[n]},"Note formatting lost half-open scope");
            require(paragraph_targets(notes.snapshot(),{note_range.last,note_range.first})==paragraph_targets(notes.snapshot(),note_range),"Reversed note range lost scope");
            ParagraphFormatPatch note_patch;note_patch.alignment=Alignment::center;note_patch.after=100;
            apply_format(notes,note_range,note_patch);
            require(paragraph_format(notes.snapshot(),note_range).alignment==Alignment::center && find_paragraph(*notes.snapshot(),ends[n]).style.layout.alignment==Alignment::left,"Note formatting escaped its selected paragraphs");
            notes.undo();require(find_paragraph(*notes.snapshot(),starts[n]).style.layout.alignment==Alignment::left,"Note formatting Undo failed");
        }
        require(find_paragraph(*notes.snapshot(),1).style==body_style,"Note formatting changed body style");
        rejects([&] {paragraph_targets(notes.snapshot(),{{{starts[0],0}},{{starts[1],0}}});});
        std::cout << "PASS paragraph targets, mixed state, formatting/presets, atomic undo, point input and cell boundaries\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
