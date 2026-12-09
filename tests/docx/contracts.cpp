// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/docx.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace turjan;
namespace {
void require(bool condition, const std::string &detail) {
    if (!condition)
        throw std::runtime_error(detail);
}
std::vector<std::uint8_t> read(const std::filesystem::path &path) {
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Cannot read test input");
    return {std::istreambuf_iterator<char>(input), {}};
}
void save(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(output), "Cannot save test output");
}
void report(const std::vector<DocxIssue> &issues) {
    for (const auto &issue : issues)
        std::cout << (issue.kind == DocxIssueKind::unsupported ? "UNSUPPORTED " : "INFO ") << issue.code
                  << " | " << issue.part << " | " << issue.detail << '\n';
}
ParagraphId first(const DocumentState &state, StoryId owner) {
    return find_story(state, owner).blocks.front().id;
}

// Build synthetic content through the public editing API. Nothing reads a host
// document, font file, recovery store, clipboard or user profile.
DocumentCheckpoint fixture(bool tables) {
    Document document;
    document.edit("Synthetic DOCX", [&](Edit &edit) {
        NamedStyle base;
        base.key = "base";
        base.name = "Interchange base";
        base.character.family = "Times New Roman";
        base.character.size = 240;
        base.character.bold = true;
        base.layout.tabs = {720, 1440};
        base.layout.space_after = 120;
        base.layout.widow_control = true;
        const auto base_id = edit.add_named_style(base);
        NamedStyle heading;
        heading.key = "heading";
        heading.name = "Interchange heading";
        heading.based_on = base_id;
        heading.next = base_id;
        heading.character.bold = false;
        heading.character.italic = true;
        heading.layout.keep_with_next = true;
        const auto heading_id = edit.add_named_style(heading);
        edit.insert({1, 0}, "Café | Café | 世界 | 👩🏽‍💻 | שלום\tsecond\nsoft line");
        edit.apply_named_style(1, heading_id);
        auto style = find_paragraph(edit.state(), 1).style;
        style.layout.tabs = {1440, 2880};
        style.layout.left_indent = 120;
        style.layout.first_line_indent = -60;
        style.layout.line_spacing = {LineSpacingRule::at_least, 280};
        style.layout_origin = StyleOrigin::direct;
        edit.set_style(1, style);
        CharacterFormatPatch format;
        format.bold = true;
        format.italic = false;
        format.underline = TextLine::double_wave;
        format.strike = TextLine::single;
        format.color = 0x123456;
        format.underline_color = 0x800000;
        format.highlight = 0xffff00;
        format.tracking = 12;
        format.scale_percent = 95;
        format.baseline_raise = 20;
        format.kerning = KerningMode::threshold;
        format.kerning_minimum = 240;
        edit.format_characters(1, 0, 5, format);
        edit.add_bookmark("SyntheticBookmark", {{{1, 0}}, {{1, 5}}});
        const auto tail = edit.append_paragraph("After the heading");
        edit.apply_named_style(tail, base_id);
        for (int i = 0; i < 18; ++i) {
            const auto p = edit.append_paragraph("Underline and effects");
            CharacterFormatPatch effect;
            effect.underline = static_cast<TextLine>(i);
            effect.strike = i % 2 ? TextLine::double_line : TextLine::single;
            effect.shadow = i == 1;
            effect.outline = i == 2;
            effect.emboss = i == 3;
            effect.engrave = i == 4;
            effect.small_caps = i == 5;
            effect.all_caps = i == 6;
            effect.hidden = i == 7;
            effect.script = i == 8   ? ScriptPosition::superscript
                            : i == 9 ? ScriptPosition::subscript
                                     : ScriptPosition::normal;
            edit.format_characters(p, 0, 21, effect);
        }
        if (!tables)
            return;
        const auto id = edit.insert_table(body_story, 1, 3, 3);
        edit.set_table_column_widths(id, {1800, 2400, 3000});
        auto properties = find_table(edit.state(), id).properties;
        properties.title = "Synthetic table";
        properties.description = "Merged and nested cells";
        properties.left_indent = 120;
        properties.alignment = TableAlignment::left;
        properties.cell_margins = {80, 100, 60, 120};
        edit.set_table_properties(id, properties);
        edit.set_table_header_rows(id, 1);
        edit.set_table_row_height(id, 0, {RowHeightRule::minimum, 400, false});
        edit.set_table_row_height(id, 1, {RowHeightRule::automatic, 0, true});
        edit.merge_table_cells(id, {1, 0, 2, 1});
        edit.merge_table_cells(id, {0, 1, 1, 2});
        const auto cells = find_table(edit.state(), id).cells;
        for (std::size_t i = 0; i < cells.size(); ++i)
            edit.insert({first(edit.state(), cells[i]), 0}, "Cell " + std::to_string(i));
        edit.set_cell_vertical_alignment(cells[2], CellVerticalAlignment::bottom);
        edit.set_cell_margins(cells[2], {40, 60, 80, 100});
        edit.set_cell_shading(cells[2], {0xeeeeff, 0x336699, ShadingPattern::percent_25});
        edit.set_cell_text_direction(cells.back(), CellTextDirection::clockwise);
        edit.format_table_borders(id, {0, 0, 3, 3}, BorderScope::outside,
                                  CellBorder{BorderLine::double_line, 20, 0x123456});
        const auto nested = edit.insert_table(cells.front(), 1, 1, 2);
        edit.insert({first(edit.state(), find_table(edit.state(), nested).cells.front()), 0}, "Nested text");
        edit.append_paragraph(cells.front(), ""); // Explicit required Word tail.
    });
    return document.checkpoint();
}

CellBorder edge_at(const Table &table, bool horizontal, std::size_t row, std::size_t column) {
    for (const auto &edge : table.borders)
        if (edge.horizontal == horizontal && edge.row == row && edge.column == column)
            return edge.style;
    CellBorder result;
    if (table.properties.style == TableStyle::plain)
        result.line = BorderLine::none;
    return result;
}

// Compare semantic source order and resolved properties, independent of IDs,
// registry allocation order and sparse-vs-materialized border storage.
void compare_story(const DocumentState &a, StoryId ai, const DocumentState &b, StoryId bi) {
    if(ai==body_story && bi==body_story) {
        const auto x=list_labels(a),y=list_labels(b);require(x.size()==y.size(),"List label count changed");
        for(std::size_t i=0;i<x.size();++i) require(x[i].second==y[i].second,"List continuation/restart changed");
    }
    const auto &left = find_story(a, ai);
    const auto &right = find_story(b, bi);
    require(left.blocks.size() == right.blocks.size(), "Story block count changed");
    for (std::size_t i = 0; i < left.blocks.size(); ++i) {
        const auto x = left.blocks[i], y = right.blocks[i];
        require(x.kind == y.kind, "Story block kind changed");
        if (x.kind == BlockKind::paragraph) {
            const auto &p = find_paragraph(a, x.id);
            const auto &q = find_paragraph(b, y.id);
            require(p.text == q.text, "UTF-8 text changed");
            require(p.hyperlinks == q.hyperlinks,"Hyperlink ranges/targets changed");
            require(bool(p.list)==bool(q.list),"List membership changed");
            if(p.list) {
                const auto& pl=find_list(a,p.list);const auto& ql=find_list(b,q.list);
                require(pl.kind==ql.kind && pl.start==ql.start && pl.pattern==ql.pattern,"List definition changed");
            }
            require(p.style.layout == q.style.layout, "Paragraph layout changed: " + p.text);
            for (std::size_t byte = 0; byte <= p.text.size(); ++byte)
                require(character_style_at(p, byte) == character_style_at(q, byte),
                        "Effective character formatting changed: " + p.text + " @" + std::to_string(byte));
        } else {
            const auto &p = find_table(a, x.id);
            const auto &q = find_table(b, y.id);
            require(p.rows == q.rows && p.columns == q.columns, "Table dimensions changed");
            require(table_cell_extents(p) == table_cell_extents(q), "Cell ownership/span changed");
            require(p.properties == q.properties, "Table properties changed");
            require(p.column_widths == q.column_widths && p.header_rows == q.header_rows,
                    "Table width/headers changed");
            for (std::size_t row = 0; row < p.rows; ++row)
                require(table_row_height(p, row) == table_row_height(q, row), "Row properties changed");
            for (const auto &cell : table_cell_extents(p)) {
                for (std::size_t c = cell.column; c < cell.column + cell.columns; ++c) {
                    require(edge_at(p, true, cell.row, c) == edge_at(q, true, cell.row, c),
                            "Top border changed");
                    require(edge_at(p, true, cell.row + cell.rows, c) ==
                                edge_at(q, true, cell.row + cell.rows, c),
                            "Bottom border changed");
                }
                for (std::size_t r = cell.row; r < cell.row + cell.rows; ++r) {
                    require(edge_at(p, false, r, cell.column) == edge_at(q, false, r, cell.column),
                            "Left border changed");
                    require(edge_at(p, false, r, cell.column + cell.columns) ==
                                edge_at(q, false, r, cell.column + cell.columns),
                            "Right border changed");
                }
            }
            for (std::size_t cell = 0; cell < p.cells.size(); ++cell) {
                const auto &ps = find_story(a, p.cells[cell]);
                const auto &qs = find_story(b, q.cells[cell]);
                require(cell_margins(p, ps) == cell_margins(q, qs) && ps.cell_options == qs.cell_options,
                        "Cell padding/options changed");
                require(ps.shading == qs.shading && ps.vertical_alignment == qs.vertical_alignment &&
                            ps.text_direction == qs.text_direction,
                        "Cell formatting changed");
                compare_story(a, ps.id, b, qs.id);
            }
        }
    }
}
// A file opens into a live document as one undoable edit and never reuses an identity.
void open_into_live_document() {
    const Document reference(fixture(true));
    const auto bytes = export_docx(reference.snapshot()).bytes;
    Document live;
    live.edit("Working text", [](Edit &edit) {
        edit.insert({1, 0}, "Working draft");
        edit.append_paragraph("Second");
    });
    auto selection = live.track({{{2, 3}}, {{2, 3}}});
    const auto before = live.snapshot();
    const auto frontier = live.checkpoint().next_id;
    const auto imported = import_docx(bytes, {false, frontier});
    require(imported.checkpoint.next_id > frontier, "Imported frontier did not advance");
    for (const auto &paragraph : imported.checkpoint.state->paragraphs)
        require(paragraph->id >= frontier, "Imported paragraph identity below the frontier");
    live.edit(before->revision, "Open DOCX", [&](Edit &edit) { edit.replace_document(imported.checkpoint); });
    compare_story(*reference.snapshot(), body_story, *live.snapshot(), body_story);
    require(selection.value().first.position.byte_offset == 0, "Selection was not collapsed");
    require(live.undo(), "Open is not undoable");
    require(live.snapshot()->paragraphs.size() == 2 && live.snapshot()->paragraphs.front()->text == "Working draft",
            "Undo did not restore the working document");
    require(selection.value().first.position.paragraph == 2 && selection.value().first.position.byte_offset == 3,
            "Undo did not restore the selection");
    require(live.redo(), "Redo of Open failed");
    compare_story(*reference.snapshot(), body_story, *live.snapshot(), body_story);
    try {
        live.edit("Colliding identities", [&](Edit &edit) { edit.replace_document(import_docx(bytes).checkpoint); });
        throw std::runtime_error("Standalone identities replaced a live document");
    } catch (const std::invalid_argument &) {
    }
    try {
        import_docx(bytes, {false, 1});
        throw std::runtime_error("First identity 1 was accepted");
    } catch (const std::invalid_argument &) {
    }
}
void roundtrip(const std::filesystem::path &folder) {
    std::filesystem::create_directories(folder);
    for (bool tables : {false, true}) {
        Document source(fixture(tables));
        const auto frozen = source.snapshot();
        const auto encoded = export_docx(frozen);
        report(encoded.issues);
        require(encoded.bytes == export_docx(frozen).bytes, "DOCX output is nondeterministic");
        const auto imported = import_docx(encoded.bytes);
        report(imported.issues);
        Document restored(imported.checkpoint);
        compare_story(*frozen, body_story, *restored.snapshot(), body_story);
        require(restored.snapshot()->bookmarks.size() == 1, "Bookmark lost");
        require(restored.snapshot()->styles.size() == 2, "Used style hierarchy lost");
        require(source.snapshot() == frozen, "Export changed source");
        const auto name = tables ? "docx-tables.docx" : "docx-flow.docx";
        save(folder / name, encoded.bytes);
    }
    Document unsupported;
    unsupported.edit("Synthetic field", [](Edit &edit) { edit.add_field(FieldKind::page, {{1, 0}}); });
    try {
        export_docx(unsupported.snapshot());
        throw std::runtime_error("Field was silently discarded");
    } catch (const DocxUnsupported &error) {
        require(!error.issues().empty(), "Missing rejection report");
    }
    require(!export_docx(unsupported.snapshot(), {true}).issues.empty(), "Opt-in omission was not reported");
    std::stop_source stop;
    stop.request_stop();
    try {
        export_docx(unsupported.snapshot(), {}, stop.get_token());
        throw std::runtime_error("Cancellation ignored");
    } catch (const DocxCancelled &) {
    }
    open_into_live_document();
    std::cout
        << "PASS synthetic text/styles/bookmarks/effects/nested+merged tables, open into a live document and rejection/cancellation\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc == 2) {
            roundtrip(argv[1]);
            return 0;
        }
        if (argc < 3)
            throw std::invalid_argument("Usage: typelior-docx-io OUTPUT_DIR | inspect INPUT [OUTPUT] [lossy] "
                                        "| compare ORIGINAL WORD_SAVED");
        if (std::string_view(argv[1]) == "compare") {
            require(argc == 4, "compare needs two owned inputs");
            const auto a = import_docx(read(argv[2])), b = import_docx(read(argv[3]));
            report(b.issues);
            compare_story(*a.checkpoint.state, body_story, *b.checkpoint.state, body_story);
            return 0;
        }
        require(std::string_view(argv[1]) == "inspect", "Unknown operation");
        const auto result = import_docx(read(argv[2]), {argc > 4 && std::string_view(argv[4]) == "lossy"});
        report(result.issues);
        std::cout << "PARAGRAPHS " << result.checkpoint.state->paragraphs.size() << " TABLES "
                  << result.checkpoint.state->tables.size() << '\n';
        if (argc > 3) {
            const auto output = export_docx(result.checkpoint.state);
            report(output.issues);
            save(argv[3], output.bytes);
        }
    } catch (const DocxUnsupported &error) {
        report(error.issues());
        return 3;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
