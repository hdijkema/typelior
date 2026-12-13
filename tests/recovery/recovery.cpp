// SPDX-License-Identifier: LGPL-3.0-or-later
#include "recovery.h"
#include <turjan/text_editor.h>
#include <algorithm>
#include <array>
#include <sqlite3.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

using namespace turjan;
using namespace typelior;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
void sql(const std::filesystem::path& path, const char* command) {
    sqlite3* database = nullptr;
    const auto name = path.u8string();
    require(sqlite3_open(reinterpret_cast<const char*>(name.c_str()), &database) == SQLITE_OK, "Test SQLite open failed");
    const auto result = sqlite3_exec(database, command, nullptr, nullptr, nullptr);
    sqlite3_close(database);
    require(result == SQLITE_OK, "Test SQL failed");
}
// Independently query retained rows after the worker reports a completed request.
int checkpoint_count(const std::filesystem::path& path) {
    sqlite3* database = nullptr;
    const auto name = path.u8string();
    require(sqlite3_open_v2(reinterpret_cast<const char*>(name.c_str()), &database, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK,
            "Cannot inspect retained checkpoints");
    sqlite3_stmt* statement = nullptr;
    const auto prepared = sqlite3_prepare_v2(database, "SELECT count(*) FROM checkpoints", -1, &statement, nullptr);
    const bool row = prepared == SQLITE_OK && sqlite3_step(statement) == SQLITE_ROW;
    const int count = row ? sqlite3_column_int(statement, 0) : -1;
    sqlite3_finalize(statement);
    sqlite3_close(database);
    require(row, "Cannot count retained checkpoints");
    return count;
}
// Continuous edits must still publish periodically; a short burst must not
// start hundreds of complete transactions. Explicit flush and teardown drain.
void coalesced_recovery(const std::filesystem::path& directory) {
    const auto path=directory/"coalesced.sqlite";auto document=std::make_shared<Document>();
    {
        RecoveryStore store(path,document,0,100);store.flush();const auto initial=document->snapshot()->revision;
        const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(1400);
        while(std::chrono::steady_clock::now()<until) {
            document->edit("Continuous input",[](Edit& edit) {edit.insert({1,0},"x");});
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        require(store.saved_revision() && *store.saved_revision()>initial,"Continuous typing starved automatic recovery");
        require(checkpoint_count(path)<=5,"Continuous typing wrote an unbounded stream of full checkpoints");
        store.flush();require(store.saved_revision()==document->snapshot()->revision,"Urgent flush did not publish latest revision");
        document->edit("Drain pending on teardown",[](Edit& edit) {edit.insert({1,0},"tail ");});
    }
    const auto recovered=read_recovery(path);
    require(recovered && encode_checkpoint(recovered->checkpoint)==encode_checkpoint(document->checkpoint()),"Recovery teardown lost deferred input");
}

}

// Explicit isolated paths only. Reopen with an independent SQLite connection and
// simulate abandoned transactions rather than testing against application data.
int main(int argc, char** argv) {
    try {
        if (argc == 4 && std::string_view(argv[1]) == "--previous-checkpoint") {
            const auto recovered = read_recovery(std::filesystem::path(argv[2]));
            require(recovered.has_value(), "Pre-extraction checkpoint did not load");
            std::ifstream input(argv[3], std::ios::binary);
            const std::vector<unsigned char> previous{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
            require(!previous.empty() && encode_checkpoint(recovered->checkpoint) == previous,
                    "Engine extraction changed checkpoint bytes or lost authored fields");
        std::cout << "PASS pre-extraction SQLite checkpoint preserves exact canonical payload\n";
            return 0;
        }
        require(argc == 2, "Supply isolated artifact directory");
        const auto directory = std::filesystem::path(argv[1]) / std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        std::filesystem::create_directories(directory);
        coalesced_recovery(directory);
        const auto path = directory / "recovery.sqlite";
        auto document = std::make_shared<Document>();
        document->edit("Complete graph", [](Edit& edit) {
            edit.insert({1, 0}, "Cafe\xCC\x81\nsoft break");
            const auto table = edit.insert_table(body_story, 1, 1, 2);
            const auto cell = find_table(edit.state(), table).cells[0];
            edit.insert({find_story(edit.state(), cell).blocks[0].id, 0}, "Cell text");
            const auto anchor = edit.add_bookmark("frame", {{{1, 0}}, {{1, 0}}});
            const auto frame = edit.add_anchored_object(AnchoredKind::text_box, anchor);
            edit.link_text_box(frame, anchor, {});
            edit.add_field(FieldKind::bookmark_text, {{1, 0}}, anchor);
            ParagraphStyle style; style.name = "Heading 1"; style.character.family = "Liberation Sans"; style.character.size = 290;
            style.character.bold = true; style.character_origin = StyleOrigin::named_style;
            style.layout.tabs = {720, 1440}; style.layout.first_line_indent = -100;
            edit.set_style(1, style);
            edit.format_characters(1, 0, 3, {std::string("Liberation Mono"), 360, false, true});
        });
        const auto original = document->checkpoint();
        require(encode_checkpoint(decode_checkpoint(encode_checkpoint(original))) == encode_checkpoint(original), "Full graph checkpoint roundtrip lost fields");
        {
            RecoveryStore store(path, document);
            store.flush();
            for (int i = 0; i < 20; ++i) document->edit("Background writes", [](Edit& edit) { edit.insert({1, 0}, "x"); });
            store.flush();
            require(store.saved_revision() == document->snapshot()->revision, "Saved revision advanced before durable completion");
            const auto recovered = read_recovery(path);
            require(recovered && encode_checkpoint(recovered->checkpoint) == encode_checkpoint(document->checkpoint()), "Latest recovery mixed revisions");
            // Another writer starting from an obsolete head must fail without replacing it.
            RecoveryStore stale(path, std::make_shared<Document>(), 0);
            bool rejected = false;
            try { stale.flush(); } catch (const std::exception&) { rejected = true; }
            require(rejected, "Stale recovery writer overwrote newer checkpoint");
            store.retain(2); store.flush();
            require(checkpoint_count(path) == 2, "Retention completion did not bound checkpoint history");
        }
        const auto before = read_recovery(path);
        require(before.has_value(), "Missing saved checkpoint");
        // Closing SQLite with an uncommitted insert rolls it back, as at interruption.
        sql(path, "BEGIN IMMEDIATE; INSERT INTO checkpoints(revision,payload,checksum) VALUES('999',x'FF','broken')");
        require(read_recovery(path)->sequence == before->sequence, "Interrupted transaction published partial data");
        sql(path, "UPDATE checkpoints SET checksum='corrupt' WHERE sequence=(SELECT max(sequence) FROM checkpoints)");
        const auto fallback = read_recovery(path);
        require(fallback && fallback->rejected_newer == 1 && fallback->sequence < fallback->head_sequence, "Corrupt head did not recover an older complete checkpoint");
        auto restored = std::make_shared<Document>(fallback->checkpoint);
        {
            RecoveryStore resumed(path, restored, fallback->head_sequence);
            resumed.flush();
        }
        require(read_recovery(path)->rejected_newer == 0, "Recovered session did not publish a new valid head");
        const auto foreign = directory / "foreign.sqlite";
        sql(foreign, "CREATE TABLE unrelated(value TEXT); INSERT INTO unrelated VALUES('keep')");
        bool rejected = false;
        try { RecoveryStore invalid(foreign, std::make_shared<Document>()); invalid.flush(); }
        catch (const std::exception&) { rejected = true; }
        require(rejected, "Foreign SQLite database was adopted");
        auto broken = encode_checkpoint(original); broken.pop_back();
        rejected = false;
        try { (void)decode_checkpoint(broken); } catch (const std::exception&) { rejected = true; }
        require(rejected, "Truncated checkpoint was accepted");
        rejected = false;
        try {
            RecoveryStore unavailable(directory, std::make_shared<Document>());
            unavailable.flush();
        } catch (const std::exception&) { rejected = true; }
        require(rejected && read_recovery(path).has_value(), "Storage failure hid an error or damaged the existing checkpoint");
        const auto table_path = directory / "editable-table.sqlite";
        auto editable = std::make_shared<Document>();
        TextEditor table_editor(editable);
        table_editor.insert("beforeafter"); table_editor.select({{{1, 6}}, {{1, 6}}});
        const auto table_id = table_editor.insert_table(2, 2);
        table_editor.insert("caf\xC3\xA9\ncell");
        const auto cell = table_editor.selection().last.position;
        table_editor.insert_table_row(true); table_editor.insert_table_column(true);
        const auto nested_id = table_editor.insert_table(1, 1); table_editor.insert("Nested recovery");
        { RecoveryStore store(table_path, editable); store.flush(); }
        const auto table_checkpoint = read_recovery(table_path);
        require(table_checkpoint.has_value(), "Editable table checkpoint did not load");
        auto table_restored = std::make_shared<Document>(table_checkpoint->checkpoint);
        TextEditor reopened(table_restored); reopened.select({{cell}, {cell}}); reopened.insert("!");
        { RecoveryStore store(table_path, table_restored, table_checkpoint->head_sequence); store.flush(); }
        const auto table_saved = read_recovery(table_path);
        require(table_saved.has_value(), "Grown nested table checkpoint did not reopen");
        const auto restored_inner = find_story(*table_saved->checkpoint.state,
            find_table(*table_saved->checkpoint.state, nested_id).cells.front()).blocks.front().id;
        require(table_saved && find_table(*table_saved->checkpoint.state, table_id).cells.size() == 9 &&
            table_saved->checkpoint.state->tables.size() == 2 && find_table(*table_saved->checkpoint.state, nested_id).cells.size() == 1 &&
            find_paragraph(*table_saved->checkpoint.state, restored_inner).text == "Nested recovery" &&
            find_paragraph(*table_saved->checkpoint.state, cell.paragraph).text == "cell!", "Recovered table editing did not survive another SQLite publication");
        // Only documents with pixel resources use v2. Keep prior v1 bytes exact.
        const auto image_path = directory / "image-resource.sqlite";
        auto illustrated = std::make_shared<Document>();
        const std::array<std::uint8_t, 8> rgba{255, 0, 0, 255, 0, 128, 255, 64};
        ObjectId image_id = 0;
        illustrated->edit("Synthetic image resource", [&](Edit& edit) {
            const auto anchor = edit.add_bookmark("pixels", {{{1, 0}}, {{1, 0}}});
            image_id = edit.add_image(anchor, {20, 30, 720, 360}, 2, 1, rgba);
        });
        const auto image_payload = encode_checkpoint(illustrated->checkpoint());
        const auto version_offset = 8 + std::string_view("TypeliorCheckpoint").size();
        require(image_payload[version_offset] == 2 && encode_checkpoint(original)[version_offset] == 3,
            "Image resource version changed ordinary checkpoint encoding");
        require(encode_checkpoint(decode_checkpoint(image_payload)) == image_payload, "Image resource codec lost exact bytes");
        { RecoveryStore store(image_path, illustrated); store.flush(); }
        const auto image_saved = read_recovery(image_path);
        require(image_saved.has_value(), "Image recovery did not reopen");
        const auto& image_object = find_object(*image_saved->checkpoint.state, image_id);
        require(image_object.geometry == FrameGeometry{20, 30, 720, 360} && image_object.image &&
            image_object.image->width() == 2 && image_object.image->height() == 1 &&
            std::equal(image_object.image->pixels().begin(), image_object.image->pixels().end(), rgba.begin()),
            "SQLite recovery lost image dimensions, alpha or authored geometry");
        auto truncated_pixels = image_payload; truncated_pixels.pop_back();
        rejected = false;
        try { (void)decode_checkpoint(truncated_pixels); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Truncated image pixel array was accepted");
        auto unknown_version = image_payload; unknown_version[version_offset] = 99;
        rejected = false;
        try { (void)decode_checkpoint(unknown_version); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Unknown image payload version was accepted");
        auto without_image = std::make_shared<Document>(image_saved->checkpoint);
        without_image->edit("Remove recovered image", [&](Edit& edit) { edit.remove_anchored_object(image_id); });
        require(encode_checkpoint(without_image->checkpoint())[version_offset] == 1, "Image-free checkpoint did not retain v1 writer compatibility");
        without_image->undo();
        require(encode_checkpoint(without_image->checkpoint())[version_offset] == 2, "Image undo did not restore persisted resource");
        {
            // Independent placement identities share pixels across admission,
            // the v38 wire format and durable background publication.
            auto shared = std::make_shared<Document>();
            shared->edit("Two image placements", [&](Edit& edit) {
                const auto anchor = edit.add_bookmark("shared", {{{1,0}},{{1,0}}});
                edit.add_image(anchor, {0,0,720,360}, 2, 1, rgba);
                edit.add_image(anchor, {900,0,360,180}, 2, 1, rgba);
            });
            auto checkpoint = shared->checkpoint();
            auto candidate = std::make_shared<DocumentState>(*checkpoint.state);
            candidate->objects[1].image = candidate->objects[0].image;
            auto paragraph = std::make_shared<Paragraph>(*candidate->paragraphs[0]);
            paragraph->style.layout.auto_before = true;
            paragraph->style.layout.background = 0x112233;
            candidate->paragraphs[0] = paragraph;
            NamedStyle definition; definition.id = checkpoint.next_id++;
            definition.key = "recovery-shared"; definition.name = "Recovery shared";
            definition.layout.auto_before = false; definition.layout.auto_after = true;
            definition.layout.background = automatic_color;
            candidate->styles.push_back(definition);
            const auto borrowed = candidate->objects[0].image;
            shared = std::make_shared<Document>(DocumentCheckpoint{candidate,checkpoint.next_id});
            require(shared->snapshot()->objects[0].image != borrowed && shared->snapshot()->objects[0].image == shared->snapshot()->objects[1].image,
                    "Admission copied shared placements separately or retained foreign pixels");
            const auto payload = encode_checkpoint(shared->checkpoint());
            require(payload[version_offset] == 38, "Shared resources did not select v38");
            const auto restored = decode_checkpoint(payload);
            require(encode_checkpoint(restored) == payload && restored.state->objects[0].image == restored.state->objects[1].image,
                    "Shared pixels or paragraph/style overrides changed across v38");
            const auto file = directory / "shared-resources.sqlite";
            { RecoveryStore store(file, shared); store.flush(); }
            require(encode_checkpoint(read_recovery(file)->checkpoint) == payload, "Shared image publication did not reopen exactly");
            auto number = [](std::uint64_t value) {
                std::vector<unsigned char> bytes;
                for(int n=0;n<8;++n) {bytes.push_back(static_cast<unsigned char>(value));value >>= 8;}
                return bytes;
            };
            const auto first = shared->snapshot()->objects[0].id, second = shared->snapshot()->objects[1].id;
            auto marker = number(second); const auto reference = number(first);
            marker.insert(marker.end(), reference.begin(), reference.end());
            const auto at = std::search(payload.begin(),payload.end(),marker.begin(),marker.end());
            require(at != payload.end() && std::search(at+1,payload.end(),marker.begin(),marker.end()) == payload.end(), "Image-reference fixture is ambiguous");
            auto rejects_number = [&](std::size_t offset, std::uint64_t value) {
                auto damaged = payload; const auto replacement = number(value);
                std::copy(replacement.begin(),replacement.end(),damaged.begin()+offset);
                bool rejected = false;
                try { (void)decode_checkpoint(damaged); } catch(const std::invalid_argument&) { rejected = true; }
                require(rejected, "Malformed shared-resource or paragraph appearance was accepted");
            };
            const auto reference_offset = static_cast<std::size_t>(at-payload.begin())+8;
            rejects_number(reference_offset, second); // Self-reference.
            rejects_number(reference_offset, checkpoint.next_id+100); // Missing resource.
            rejects_number(payload.size()-24, 2); // Nonboolean paragraph flag.
            rejects_number(payload.size()-8, automatic_color+1); // Neither RGB nor automatic.
            rejects_number(payload.size()-32, checkpoint.next_id+100); // Unknown paragraph.
        }
        without_image->edit("Styled image document", [](Edit& edit) {
            edit.insert({1, 0}, "styled image");
            edit.format_characters(1, 0, 6, {std::string("Liberation Mono"), 360, true, {}});
        });
        const auto mixed_payload = encode_checkpoint(without_image->checkpoint());
        require(mixed_payload[version_offset] == 3 && encode_checkpoint(decode_checkpoint(mixed_payload)) == mixed_payload,
            "Character spans and owned image bytes did not coexist in v3");
        without_image->edit("Named style with spans and pixels", [](Edit& edit) {
            NamedStyle style; style.name = "Recovered style"; style.character.size = 440;
            const auto id = edit.add_named_style(style); edit.apply_named_style(1, id, false);
        });
        const auto style_payload = encode_checkpoint(without_image->checkpoint());
        require(style_payload[version_offset] == 4 && encode_checkpoint(decode_checkpoint(style_payload)) == style_payload,
            "Named definitions/links, spans and pixels did not roundtrip exactly in v4");
        auto truncated_style = style_payload; truncated_style.pop_back();
        rejected = false;
        try { (void)decode_checkpoint(truncated_style); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Truncated style link was accepted");
        auto appearance = std::make_shared<Document>(); TextEditor paint(appearance);
        paint.insert("appearance body"); paint.select({{{1,0}},{{1,10}}});
        CharacterFormatPatch effects; effects.underline = TextLine::double_line; effects.strike = TextLine::single;
        effects.color = 0x123456; effects.highlight = 0xffff00; effects.script = ScriptPosition::subscript;
        paint.format_characters(effects);
        const auto unlinked_appearance = encode_checkpoint(appearance->checkpoint());
        require(encode_checkpoint(decode_checkpoint(unlinked_appearance)) == unlinked_appearance,
            "Appearance-only v5 without named definitions did not roundtrip");
        StyleId decorated_style = 0;
        appearance->edit("Appearance definition",[&](Edit& edit) {
            NamedStyle style; style.name = "Decorated"; style.character = effects;
            decorated_style = edit.add_named_style(style);
            edit.apply_named_style(edit.append_paragraph("inherited appearance"),decorated_style);
        });
        const auto appearance_bytes = encode_checkpoint(appearance->checkpoint());
        require(appearance_bytes[version_offset] == 5,"New appearance did not use v5");
        auto recovered_appearance = std::make_shared<Document>(decode_checkpoint(appearance_bytes));
        require(encode_checkpoint(recovered_appearance->checkpoint()) == appearance_bytes &&
            find_named_style(*recovered_appearance->snapshot(),decorated_style).character == effects,
            "v5 appearance/default/span/style roundtrip was not exact");
        auto truncated_appearance = appearance_bytes; truncated_appearance.pop_back(); bool bad_appearance = false;
        try { (void)decode_checkpoint(truncated_appearance); } catch (const std::invalid_argument&) { bad_appearance = true; }
        require(bad_appearance,"Truncated appearance extension was accepted");

        effects.underline = TextLine::double_wave; effects.underline_color = 0x0070c0;
        effects.shadow = true; effects.outline = true; effects.emboss = false; effects.engrave = true;
        effects.small_caps = true; effects.all_caps = false; effects.hidden = false;
        paint.format_characters(effects);
        appearance->edit("Extended effect definition",[&](Edit& edit) {
            auto definition = find_named_style(edit.state(),decorated_style); definition.character = effects; edit.update_named_style(definition);
        });
        const auto effect_bytes = encode_checkpoint(appearance->checkpoint());
        require(effect_bytes[version_offset] == 6,"New effects did not select checkpoint v6");
        auto restored_effects = std::make_shared<Document>(decode_checkpoint(effect_bytes));
        require(encode_checkpoint(restored_effects->checkpoint()) == effect_bytes &&
            find_named_style(*restored_effects->snapshot(),decorated_style).character == effects,
            "v6 default/span/style/optional-false roundtrip was not exact");
        const auto effect_database = directory / "font-effects.sqlite";
        { RecoveryStore effect_store(effect_database,appearance); effect_store.flush(); }
        const auto reopened_effects = read_recovery(effect_database);
        require(reopened_effects && encode_checkpoint(reopened_effects->checkpoint) == effect_bytes,
            "SQLite publication/reopen lost font effects");
        auto truncated_effects = effect_bytes; truncated_effects.pop_back(); bad_appearance = false;
        try { (void)decode_checkpoint(truncated_effects); } catch (const std::invalid_argument&) { bad_appearance = true; }
        require(bad_appearance,"Truncated font effects were silently accepted");

        effects.scale_percent=95; effects.tracking=-12; effects.baseline_raise=40;
        effects.kerning=KerningMode::disabled; effects.kerning_minimum=0;
        paint.format_characters(effects);
        appearance->edit("Book typography definition",[&](Edit& edit) {
            auto definition=find_named_style(edit.state(),decorated_style); definition.character=effects; edit.update_named_style(definition);
        });
        const auto typography_bytes=encode_checkpoint(appearance->checkpoint());
        require(typography_bytes[version_offset]==7,"Book typography did not select checkpoint v7");
        const auto restored_typography=decode_checkpoint(typography_bytes);
        require(encode_checkpoint(restored_typography)==typography_bytes &&
                find_named_style(*restored_typography.state,decorated_style).character==effects,
                "Typography/default/span/style/explicit-zero v7 roundtrip was not exact");
        const auto typography_database=directory/"typography.sqlite";
        { RecoveryStore saved(typography_database,appearance); saved.flush(); }
        const auto reopened_typography=read_recovery(typography_database);
        require(reopened_typography && encode_checkpoint(reopened_typography->checkpoint)==typography_bytes,"SQLite reopen lost book typography");
        auto truncated_typography=typography_bytes; truncated_typography.pop_back(); bad_appearance=false;
        try { (void)decode_checkpoint(truncated_typography); } catch(const std::invalid_argument&) { bad_appearance=true; }
        require(bad_appearance,"Truncated typography was accepted");
        require(encode_checkpoint(decode_checkpoint(effect_bytes))==effect_bytes && encode_checkpoint(decode_checkpoint(appearance_bytes))==appearance_bytes,
                "New typography changed exact v5/v6 re-encoding");
        appearance->edit("Line-spacing definition",[&](Edit& edit) {
            auto definition=find_named_style(edit.state(),decorated_style); definition.layout.line_spacing=LineSpacing{LineSpacingRule::exact,290};
            edit.update_named_style(definition); edit.apply_named_style(1,decorated_style);
        });
        const auto spacing_bytes=encode_checkpoint(appearance->checkpoint());
        require(spacing_bytes[version_offset]==8,"Line spacing did not select v8");
        const auto restored_spacing=decode_checkpoint(spacing_bytes);
        require(encode_checkpoint(restored_spacing)==spacing_bytes && find_named_style(*restored_spacing.state,decorated_style).layout.line_spacing==
                std::optional<LineSpacing>{{LineSpacingRule::exact,290}},"Line-spacing default/definition roundtrip was not exact");
        const auto spacing_database=directory/"line-spacing.sqlite";
        { RecoveryStore saved(spacing_database,appearance); saved.flush(); }
        require(encode_checkpoint(read_recovery(spacing_database)->checkpoint)==spacing_bytes,"SQLite reopen lost line spacing");
        auto truncated_spacing=spacing_bytes; truncated_spacing.pop_back(); bad_appearance=false;
        try { (void)decode_checkpoint(truncated_spacing); } catch(const std::invalid_argument&) { bad_appearance=true; }
        require(bad_appearance,"Truncated line spacing was accepted");
        require(encode_checkpoint(decode_checkpoint(typography_bytes))==typography_bytes,"Line spacing changed exact legacy v7 bytes");
        appearance->edit("Explicit inherited single",[&](Edit& edit) {
            auto definition=find_named_style(edit.state(),decorated_style); definition.layout.line_spacing=LineSpacing{}; edit.update_named_style(definition);
        });
        const auto explicit_single=encode_checkpoint(appearance->checkpoint());
        require(explicit_single[version_offset]==8 && find_named_style(*decode_checkpoint(explicit_single).state,decorated_style).layout.line_spacing==
                std::optional<LineSpacing>{LineSpacing{}},"Explicit default-valued spacing was lost");
        const auto before_flow_revision=appearance->snapshot()->revision;
        appearance->edit("Pagination definition",[&](Edit& edit) {
            auto definition=find_named_style(edit.state(),decorated_style);
            definition.layout.keep_with_next=true; definition.layout.keep_lines=false; definition.layout.widow_control=true;
            edit.update_named_style(definition); edit.apply_named_style(1,decorated_style);
        });
        const auto flow_revision=appearance->snapshot()->revision;
        const auto flow_bytes=encode_checkpoint(appearance->checkpoint());
        require(flow_bytes[version_offset]==9,"Pagination did not select v9");
        const auto restored_flow=decode_checkpoint(flow_bytes);
        require(encode_checkpoint(restored_flow)==flow_bytes && !*find_named_style(*restored_flow.state,decorated_style).layout.keep_lines &&
                restored_flow.state->paragraphs[0]->style.layout.keep_with_next && restored_flow.state->paragraphs[0]->style.layout.widow_control,
                "Pagination lost explicit false, inherited style or resolved values");
        const auto flow_database=directory/"pagination.sqlite";
        { RecoveryStore saved(flow_database,appearance); saved.flush(); }
        require(encode_checkpoint(read_recovery(flow_database)->checkpoint)==flow_bytes,"SQLite reopen lost pagination");
        // Undo/Redo publish new revisions; compare exact authored payloads after
        // normalizing only that deliberately monotonic metadata field.
        auto authored_payload=[&](std::uint64_t revision) {
            auto checkpoint=appearance->checkpoint(); auto state=std::make_shared<DocumentState>(*checkpoint.state);
            state->revision=revision; checkpoint.state=state; return encode_checkpoint(checkpoint);
        };
        appearance->undo(); require(authored_payload(before_flow_revision)==explicit_single,"Pagination Undo did not restore exact legacy authored state");
        appearance->redo(); require(authored_payload(flow_revision)==flow_bytes,"Pagination Redo lost authored state");
        auto truncated_flow=flow_bytes; truncated_flow.pop_back(); bad_appearance=false;
        try { (void)decode_checkpoint(truncated_flow); } catch(const std::invalid_argument&) { bad_appearance=true; }
        require(bad_appearance,"Truncated pagination was accepted");
        require(encode_checkpoint(decode_checkpoint(spacing_bytes))==spacing_bytes,"Pagination changed exact legacy v8 bytes");
        {
            // Band deletion uses existing graph fields: the same historical codec and
            // SQLite writer must retain nested ownership through deletion and history.
            auto table_document=std::make_shared<Document>(); TextEditor band_editor(table_document);
            const auto outer=band_editor.insert_table(2,2);
            const auto initial_cells=find_table(*table_document->snapshot(),outer).cells;
            const auto outer_paragraph=band_editor.selection().last.position.paragraph;
            band_editor.insert_table(1,1); band_editor.insert("nested recovery");
            band_editor.select({{{outer_paragraph,0}},{{outer_paragraph,0}}});
            const auto original_version=encode_checkpoint(table_document->checkpoint())[version_offset];
            const auto table_database=directory/"table-band-removal.sqlite";
            RecoveryStore table_store(table_database,table_document);
            band_editor.remove_table_column();
            const auto reduced_bytes=encode_checkpoint(table_document->checkpoint());
            require(reduced_bytes[version_offset]==original_version && table_document->snapshot()->tables.size()==1,
                    "Band deletion changed format version or retained nested ownership");
            table_store.flush();
            require(encode_checkpoint(read_recovery(table_database)->checkpoint)==reduced_bytes,
                    "SQLite reopen lost deleted table band");
            auto reduced_table_document=std::make_shared<Document>(decode_checkpoint(reduced_bytes)); TextEditor restored_editor(reduced_table_document);
            const auto restored_cell=find_table(*reduced_table_document->snapshot(),outer).cells.front();
            const auto restored_paragraph=find_story(*reduced_table_document->snapshot(),restored_cell).blocks.front().id;
            restored_editor.select({{{restored_paragraph,0}},{{restored_paragraph,0}}}); restored_editor.insert("still editable");
            table_document->undo(); table_store.flush();
            const auto undo_table=read_recovery(table_database)->checkpoint;
            require(undo_table.state->tables.size()==2 && find_table(*undo_table.state,outer).cells==initial_cells,
                    "Persisted band Undo lost nested table identities");
            table_document->redo(); table_store.flush();
            require(encode_checkpoint(read_recovery(table_database)->checkpoint)==encode_checkpoint(table_document->checkpoint()),
                    "Persisted band Redo differs from current authored graph");
        }
        {
            auto widths_document=std::make_shared<Document>(); TextEditor widths_editor(widths_document);
            const auto widths_table=widths_editor.insert_table(2,2);
            const auto widths_automatic_bytes=encode_checkpoint(widths_document->checkpoint());
            widths_document->edit("Width recovery",[&](Edit& edit) { edit.set_table_column_widths(widths_table,{1440,4320}); });
            const auto widths_bytes=encode_checkpoint(widths_document->checkpoint());
            require(widths_bytes[version_offset]==10,"Custom widths did not select conditional payload v10");
            const auto widths_restored=decode_checkpoint(widths_bytes);
            require(encode_checkpoint(widths_restored)==widths_bytes && find_table(*widths_restored.state,widths_table).column_widths==std::vector<Twips>{1440,4320},
                    "v10 width roundtrip was not exact");
            const auto widths_database=directory/"table-widths.sqlite";
            RecoveryStore widths_saved(widths_database,widths_document); widths_saved.flush();
            require(encode_checkpoint(read_recovery(widths_database)->checkpoint)==widths_bytes,"SQLite reopen lost custom widths");
            widths_document->undo(); widths_saved.flush();
            require(find_table(*read_recovery(widths_database)->checkpoint.state,widths_table).column_widths.empty(),"Persisted width Undo lost automatic mode");
            widths_document->redo(); widths_saved.flush();
            require(find_table(*read_recovery(widths_database)->checkpoint.state,widths_table).column_widths==std::vector<Twips>{1440,4320},"Persisted width Redo lost widths");
            auto widths_truncated=widths_bytes; widths_truncated.pop_back(); bool widths_rejected=false;
            try { (void)decode_checkpoint(widths_truncated); } catch(const std::invalid_argument&) { widths_rejected=true; }
            require(widths_rejected,"Truncated v10 width was accepted");
            auto widths_invalid=widths_bytes; std::fill(widths_invalid.end()-8,widths_invalid.end(),static_cast<unsigned char>(0)); widths_invalid[widths_invalid.size()-8]=216; widths_rejected=false;
            try { (void)decode_checkpoint(widths_invalid); } catch(const std::invalid_argument&) { widths_rejected=true; }
            require(widths_rejected,"Imported width with no text space was accepted");
            require(encode_checkpoint(decode_checkpoint(widths_automatic_bytes))==widths_automatic_bytes && encode_checkpoint(decode_checkpoint(flow_bytes))==flow_bytes,
                    "Width extension changed exact legacy v1/v9 byte profiles");
        }
        {
            auto property_document=std::make_shared<Document>(); TextEditor property_editor(property_document);
            const auto property_table=property_editor.insert_table(2,2);
            TableProperties props; props.alignment=TableAlignment::center; props.left_indent=360; props.title="Accessible table"; props.description="UTF-8 caf\xC3\xA9\nDescription";
            property_document->edit("Properties",[&](Edit& edit) { edit.set_table_properties(property_table,props); });
            const auto property_bytes=encode_checkpoint(property_document->checkpoint());
            require(property_bytes[version_offset]==11 && encode_checkpoint(decode_checkpoint(property_bytes))==property_bytes &&
                find_table(*decode_checkpoint(property_bytes).state,property_table).properties==props,"v11 table metadata roundtrip was not exact");
            const auto property_database=directory/"table-properties.sqlite";
            RecoveryStore property_store(property_database,property_document); property_store.flush();
            require(encode_checkpoint(read_recovery(property_database)->checkpoint)==property_bytes,"SQLite reopen lost table metadata");
            property_document->undo(); property_store.flush();
            require(find_table(*read_recovery(property_database)->checkpoint.state,property_table).properties==TableProperties{},"Persisted table properties Undo lost defaults");
            auto property_broken=property_bytes; property_broken.pop_back(); bool property_rejected=false;
            try { (void)decode_checkpoint(property_broken); } catch(const std::invalid_argument&) { property_rejected=true; }
            require(property_rejected,"Truncated v11 table metadata was accepted");
        }
        {
            auto span_doc=std::make_shared<Document>(); TextEditor span_editor(span_doc);
            const auto tid=span_editor.insert_table(2,3); const auto span_original=find_table(*span_doc->snapshot(),tid);
            span_editor.insert("Retained text"); span_editor.select_cells(tid,span_original.cells[0],span_original.cells[4]); span_editor.merge_cells();
            const auto span_bytes=encode_checkpoint(span_doc->checkpoint());
            require(span_bytes[version_offset]==12 && encode_checkpoint(decode_checkpoint(span_bytes))==span_bytes,"v12 span roundtrip was not exact");
            const auto database=directory/"table-spans.sqlite"; RecoveryStore span_store(database,span_doc); span_store.flush();
            require(encode_checkpoint(read_recovery(database)->checkpoint)==span_bytes,"SQLite reopening lost merged topology");
            span_editor.split_cell(3,2); span_store.flush();
            const auto split_bytes=encode_checkpoint(span_doc->checkpoint());
            require(encode_checkpoint(read_recovery(database)->checkpoint)==split_bytes,"SQLite reopening lost grid refinement");
            span_doc->undo(); span_store.flush();
            require(find_table(*read_recovery(database)->checkpoint.state,tid).spans==find_table(*decode_checkpoint(span_bytes).state,tid).spans,"Persisted split Undo lost merged coverage");
            // Split/join need no new payload: owners/ordered blocks/spans already
            // encode the topology. Reopen SQLite after each atomic operation.
            ObjectId lower_table=0;
            span_doc->edit("Split table for recovery",[&](Edit& edit) {
                edit.split_table_cell(tid,span_original.cells[0],2,1);
                lower_table=edit.split_table(tid,1);
            });
            span_store.flush(); const auto topology_bytes=encode_checkpoint(span_doc->checkpoint());
            const auto topology_reopened=read_recovery(database)->checkpoint;
            require(encode_checkpoint(topology_reopened)==topology_bytes && table_join_candidate(*topology_reopened.state,tid)==lower_table,"SQLite reopening lost split-table neighbor topology");
            span_doc->edit("Join tables for recovery",[&](Edit& edit) { edit.join_tables(tid); }); span_store.flush();
            const auto joined_bytes=encode_checkpoint(span_doc->checkpoint());
            require(encode_checkpoint(read_recovery(database)->checkpoint)==joined_bytes,"SQLite reopening lost joined table");
            span_doc->undo(); span_store.flush();
            require(table_join_candidate(*read_recovery(database)->checkpoint.state,tid)==lower_table,"Persisted join Undo lost lower table identity");
            auto span_broken=span_bytes; span_broken.pop_back(); bool span_rejected=false;
            try { (void)decode_checkpoint(span_broken); } catch(const std::invalid_argument&) { span_rejected=true; }
            require(span_rejected,"Truncated span records were accepted");
            span_broken=span_bytes; std::fill(span_broken.end()-8,span_broken.end(),static_cast<unsigned char>(0)); span_rejected=false;
            try { (void)decode_checkpoint(span_broken); } catch(const std::invalid_argument&) { span_rejected=true; }
            require(span_rejected,"Zero span width was accepted from recovery");
        }
        {
            auto aligned=std::make_shared<Document>(); TextEditor editor(aligned);
            const auto tid=editor.insert_table(1,3); const auto cells=find_table(*aligned->snapshot(),tid).cells;
            const auto previous=aligned->checkpoint(); const auto old_bytes=encode_checkpoint(previous);
            aligned->edit("Vertical alignment",[&](Edit& edit) {
                edit.set_cell_vertical_alignment(cells[1],CellVerticalAlignment::center);
                edit.set_cell_vertical_alignment(cells[2],CellVerticalAlignment::bottom);
            });
            const auto bytes=encode_checkpoint(aligned->checkpoint());
            require(bytes[version_offset]==13 && encode_checkpoint(decode_checkpoint(bytes))==bytes,"v13 cell alignment roundtrip failed");
            const auto database=directory/"cell-alignment.sqlite"; RecoveryStore store(database,aligned); store.flush();
            const auto opened=read_recovery(database)->checkpoint;
            require(find_story(*opened.state,cells[1]).vertical_alignment==CellVerticalAlignment::center && find_story(*opened.state,cells[2]).vertical_alignment==CellVerticalAlignment::bottom,"SQLite reopening lost vertical alignment");
            aligned->undo(); store.flush();
            require(find_story(*read_recovery(database)->checkpoint.state,cells[1]).vertical_alignment==CellVerticalAlignment::top,"Persisted alignment Undo failed");
            require(encode_checkpoint(decode_checkpoint(old_bytes))==old_bytes,"Default alignment changed older profile bytes");
            auto invalid=bytes; std::fill(invalid.end()-8,invalid.end(),static_cast<unsigned char>(255)); bool alignment_rejected=false;
            try { (void)decode_checkpoint(invalid); } catch(const std::invalid_argument&) { alignment_rejected=true; }
            require(alignment_rejected,"Invalid v13 alignment enumeration was accepted");
            invalid=bytes; invalid.pop_back(); alignment_rejected=false;
            try { (void)decode_checkpoint(invalid); } catch(const std::invalid_argument&) { alignment_rejected=true; }
            require(alignment_rejected,"Truncated v13 alignment was accepted");
        }
        {
            auto heights=std::make_shared<Document>(); TextEditor rows(heights); const auto id=rows.insert_table(2,2);
            const auto prior=encode_checkpoint(heights->checkpoint());
            heights->edit("Row dimensions",[&](Edit& e) { e.set_table_row_height(id,0,{RowHeightRule::minimum,720}); e.set_table_row_height(id,1,{RowHeightRule::exact,1440}); });
            const auto bytes=encode_checkpoint(heights->checkpoint());
            require(bytes[version_offset]==14 && encode_checkpoint(decode_checkpoint(bytes))==bytes,"v14 height roundtrip failed");
            const auto row_path=directory/"row-height.sqlite"; RecoveryStore store(row_path,heights); store.flush();
            require(find_table(*read_recovery(row_path)->checkpoint.state,id).row_heights==find_table(*heights->snapshot(),id).row_heights,"SQLite lost row heights");
            heights->undo(); store.flush();
            require(find_table(*read_recovery(row_path)->checkpoint.state,id).row_heights.empty(),"Persisted row Undo lost automatic profile");
            require(encode_checkpoint(decode_checkpoint(prior))==prior,"Row defaults changed older bytes");
            auto broken_rows=bytes; broken_rows.pop_back(); bool row_rejected=false;
            try { (void)decode_checkpoint(broken_rows); } catch(const std::invalid_argument&) { row_rejected=true; }
            require(row_rejected,"Truncated row heights accepted");
            broken_rows=bytes; std::fill(broken_rows.end()-8,broken_rows.end(),static_cast<unsigned char>(0)); row_rejected=false;
            try { (void)decode_checkpoint(broken_rows); } catch(const std::invalid_argument&) { row_rejected=true; }
            require(row_rejected,"Exact row with zero height accepted");
        }
        {
            auto geometry=std::make_shared<Document>(); TextEditor view(geometry); const auto id=view.insert_table(2,2);
            const auto prior=encode_checkpoint(geometry->checkpoint()); const auto geometry_cell=find_table(*geometry->snapshot(),id).cells[0];
            geometry->edit("Advanced geometry",[&](Edit& edit) {
                auto props=find_table(edit.state(),id).properties; props.relative_width=6500; props.right_to_left=true;
                edit.set_table_properties(id,props); edit.set_cell_margins(geometry_cell,{240,120,360,0});
            });
            const auto bytes=encode_checkpoint(geometry->checkpoint()); require(bytes[version_offset]==15,"Advanced geometry did not select v15");
            require(encode_checkpoint(decode_checkpoint(bytes))==bytes,"v15 geometry roundtrip failed");
            const auto store_path=directory/"advanced-table.sqlite"; RecoveryStore store(store_path,geometry); store.flush();
            const auto geometry_reopened=read_recovery(store_path)->checkpoint;
            require(find_table(*geometry_reopened.state,id).properties.relative_width==6500 && find_table(*geometry_reopened.state,id).properties.right_to_left && find_story(*geometry_reopened.state,geometry_cell).margins==CellMargins{240,120,360,0},"SQLite lost percent/RTL/margins");
            geometry->undo(); store.flush(); require(encode_checkpoint(decode_checkpoint(prior))==prior,"Geometry defaults changed older bytes");
            auto invalid_geometry=bytes; invalid_geometry.pop_back(); bool geometry_rejected=false;
            try { (void)decode_checkpoint(invalid_geometry); } catch(const std::invalid_argument&) { geometry_rejected=true; }
            require(geometry_rejected,"Truncated margin data accepted");
        }
            {
            auto styled=std::make_shared<Document>(); TextEditor view(styled); const auto id=view.insert_table(2,2); const auto first_cell=find_table(*styled->snapshot(),id).cells[0];
            styled->edit("Appearance",[&](Edit& edit) {
                auto props=find_table(edit.state(),id).properties; props.style=TableStyle::green; props.header_row=true; props.banded_rows=true; edit.set_table_properties(id,props);
                edit.format_table_borders(id,{0,0,2,2},BorderScope::outside,CellBorder{BorderLine::double_line,20,0x336699}); edit.set_cell_shading(first_cell,{0xffeecc,0x6699aa,ShadingPattern::percent_25});
            });
            const auto bytes=encode_checkpoint(styled->checkpoint()); require(bytes[version_offset]==16 && encode_checkpoint(decode_checkpoint(bytes))==bytes,"v16 appearance roundtrip failed");
            const auto styled_path=directory/"styled-table.sqlite"; RecoveryStore store(styled_path,styled); store.flush();
            const auto styled_open=read_recovery(styled_path)->checkpoint;
            require(find_table(*styled_open.state,id).borders==find_table(*styled->snapshot(),id).borders && find_story(*styled_open.state,first_cell).shading==CellShading{0xffeecc,0x6699aa,ShadingPattern::percent_25},"SQLite lost shared borders or shading");
            styled->undo(); store.flush(); require(find_table(*read_recovery(styled_path)->checkpoint.state,id).borders.empty(),"Persisted style Undo retained borders");
            auto bad_style=bytes; bad_style.pop_back(); bool style_rejected=false; try { (void)decode_checkpoint(bad_style); } catch(const std::invalid_argument&) { style_rejected=true; }
            require(style_rejected,"Truncated style accepted");
        }
        {
            auto direction=std::make_shared<Document>(); TextEditor view(direction); const auto id=view.insert_table(1,2); const auto cells=find_table(*direction->snapshot(),id).cells;
            const auto prior=encode_checkpoint(direction->checkpoint());
            direction->edit("Rotated cells",[&](Edit& edit) { edit.set_cell_text_direction(cells[0],CellTextDirection::clockwise); edit.set_cell_text_direction(cells[1],CellTextDirection::counterclockwise); });
            const auto bytes=encode_checkpoint(direction->checkpoint()); require(bytes[version_offset]==17 && encode_checkpoint(decode_checkpoint(bytes))==bytes,"v17 direction roundtrip failed");
            const auto file=directory/"cell-direction.sqlite"; RecoveryStore store(file,direction); store.flush();
            require(find_story(*read_recovery(file)->checkpoint.state,cells[1]).text_direction==CellTextDirection::counterclockwise,"SQLite lost cell text direction");
            direction->undo(); store.flush(); require(encode_checkpoint(read_recovery(file)->checkpoint)==encode_checkpoint(direction->checkpoint()),"Persisted direction Undo failed");
            require(encode_checkpoint(decode_checkpoint(prior))==prior,"Direction defaults changed older bytes");
            for(int malformed=0;malformed<4;++malformed) {
                auto direction_bytes=bytes;
                if(malformed==0) direction_bytes.pop_back();
                if(malformed==1) { std::fill(direction_bytes.end()-8,direction_bytes.end(),static_cast<unsigned char>(0)); direction_bytes[direction_bytes.size()-8]=3; }
                if(malformed==2) std::copy(direction_bytes.end()-32,direction_bytes.end()-24,direction_bytes.end()-16);
                if(malformed==3) std::fill(direction_bytes.end()-40,direction_bytes.end()-32,static_cast<unsigned char>(0));
                bool direction_rejected=false; try { (void)decode_checkpoint(direction_bytes); } catch(const std::invalid_argument&) { direction_rejected=true; }
                require(direction_rejected,"Malformed direction tail accepted");
            }
        }
        {
            auto headers=std::make_shared<Document>(); TextEditor view(headers); const auto id=view.insert_table(4,2); const auto prior=encode_checkpoint(headers->checkpoint());
            headers->edit("Header source",[&](Edit& edit) { edit.set_table_header_rows(id,2); });
            const auto payload=encode_checkpoint(headers->checkpoint()); require(payload[version_offset]==18 && encode_checkpoint(decode_checkpoint(payload))==payload,"v18 header roundtrip failed");
            const auto file=directory/"repeated-headers.sqlite"; RecoveryStore store(file,headers); store.flush();
            require(find_table(*read_recovery(file)->checkpoint.state,id).header_rows==2,"Recovery lost header prefix");
            headers->undo(); store.flush(); require(!find_table(*read_recovery(file)->checkpoint.state,id).header_rows,"Header Undo did not reopen");
            require(encode_checkpoint(decode_checkpoint(prior))==prior,"Default header count changed older byte profiles");
            for(int malformed=0;malformed<3;++malformed) {
                auto header_bytes=payload;
                if(malformed==0) header_bytes.pop_back();
                if(malformed==1) { std::fill(header_bytes.end()-8,header_bytes.end(),static_cast<unsigned char>(0)); header_bytes[header_bytes.size()-8]=5; }
                if(malformed==2) std::fill(header_bytes.end()-16,header_bytes.end()-8,static_cast<unsigned char>(0));
                bool header_rejected=false; try { (void)decode_checkpoint(header_bytes); } catch(const std::invalid_argument&) { header_rejected=true; }
                require(header_rejected,"Malformed header prefix accepted");
            }
        }
        {
            auto kept=std::make_shared<Document>(); TextEditor view(kept); const auto id=view.insert_table(3,2); const auto prior=encode_checkpoint(kept->checkpoint());
            kept->edit("Keep table",[&](Edit& edit) { auto p=find_table(edit.state(),id).properties; p.keep_together=true; edit.set_table_properties(id,p); });
            const auto payload=encode_checkpoint(kept->checkpoint()); require(payload[version_offset]==19 && encode_checkpoint(decode_checkpoint(payload))==payload,"v19 keep rule roundtrip failed");
            const auto file=directory/"keep-table.sqlite"; RecoveryStore store(file,kept); store.flush();
            require(find_table(*read_recovery(file)->checkpoint.state,id).properties.keep_together,"Recovery lost keep rule");
            kept->undo(); store.flush(); require(!find_table(*read_recovery(file)->checkpoint.state,id).properties.keep_together,"Keep rule Undo did not reopen");
            require(encode_checkpoint(decode_checkpoint(prior))==prior,"Default keep rule changed older bytes");
            for(int malformed=0;malformed<4;++malformed) {
                auto bytes=payload;
                if(malformed==0) bytes.pop_back();
                if(malformed==1) { std::fill(bytes.end()-8,bytes.end(),static_cast<unsigned char>(0)); bytes[bytes.size()-8]=2; }
                if(malformed==2) std::fill(bytes.end()-16,bytes.end()-8,static_cast<unsigned char>(0));
                if(malformed==3) std::fill(bytes.end()-24,bytes.end()-16,static_cast<unsigned char>(0));
                bool rejected=false; try { (void)decode_checkpoint(bytes); } catch(const std::invalid_argument&) { rejected=true; }
                require(rejected,"Malformed keep rule accepted");
            }
        }
        {
            auto rows=std::make_shared<Document>(); TextEditor view(rows); const auto id=view.insert_table(2,2);
            rows->edit("Independent default table",[&](Edit& e) { e.insert_table(body_story,find_story(e.state(),body_story).blocks.size(),2,1); });
            const auto story=find_table(*rows->snapshot(),id).cells[2];
            const auto heading=find_story(*rows->snapshot(),story).blocks.front().id;
            rows->edit("Linked cell paragraphs",[&](Edit& e) { auto style=find_paragraph(e.state(),heading).style; style.layout.keep_with_next=true; e.set_style(heading,style); e.append_paragraph(story,"Following paragraph"); });
            const auto prior=encode_checkpoint(rows->checkpoint());
            rows->edit("Split permission",[&](Edit& e) { e.set_table_row_height(id,1,{RowHeightRule::automatic,0,true}); });
            const auto payload=encode_checkpoint(rows->checkpoint());
            require(payload[version_offset]==20 && encode_checkpoint(decode_checkpoint(payload))==payload,"v20 row split permission failed roundtrip");
            const auto file=directory/"split-row.sqlite"; RecoveryStore store(file,rows); store.flush();
            require(table_row_height(find_table(*read_recovery(file)->checkpoint.state,id),1).allow_split,"Row split permission was not recovered");
            require(find_paragraph(*read_recovery(file)->checkpoint.state,heading).style.layout.keep_with_next,"Recovery lost the cell paragraph link");
            rows->undo(); store.flush(); const auto row_checkpoint=read_recovery(file)->checkpoint;
            require(!table_row_height(find_table(*row_checkpoint.state,id),1).allow_split && row_checkpoint.state->revision==rows->snapshot()->revision,"Row split Undo did not recover its current source revision");
            require(encode_checkpoint(row_checkpoint)[version_offset]==prior[version_offset],"Undo retained an unnecessary v20 profile");
            require(encode_checkpoint(decode_checkpoint(prior))==prior,"Default row split profile changed historical bytes");
            for(int malformed=0;malformed<4;++malformed) {
                auto bytes=payload;
                if(malformed==0) bytes.pop_back();
                if(malformed==1) { std::fill(bytes.end()-8,bytes.end(),static_cast<unsigned char>(0)); bytes[bytes.size()-8]=2; }
                if(malformed==2) std::fill(bytes.end()-24,bytes.end()-16,static_cast<unsigned char>(0));
                if(malformed==3) std::fill(bytes.end()-32,bytes.end()-24,static_cast<unsigned char>(0));
                bool row_rejected=false; try { (void)decode_checkpoint(bytes); } catch(const std::invalid_argument&) { row_rejected=true; }
                require(row_rejected,"Malformed split permission set was accepted");
            }
        }
        {
            auto nested=std::make_shared<Document>(); ObjectId parent=0,child=0; ParagraphId text=0;
            nested->edit("Nested split recovery",[&](Edit& e) {
                parent=e.insert_table(body_story,1,2,1); const auto owner=find_table(e.state(),parent).cells[1];
                e.set_table_row_height(parent,1,{RowHeightRule::automatic,0,true});
                child=e.insert_table(owner,1,3,2); e.set_table_header_rows(child,1); e.set_table_column_widths(child,{1200,1800});
                for(std::size_t row=0;row<3;++row) e.set_table_row_height(child,row,{RowHeightRule::exact,500});
                text=find_story(e.state(),find_table(e.state(),child).cells[2]).blocks.front().id; e.insert({text,0},"Nested source");
                e.merge_table_cells(parent,{0,0,2,1}); e.set_table_row_height(parent,0,{RowHeightRule::automatic,0,true});
                e.set_cell_vertical_alignment(find_table(e.state(),parent).cells.front(),CellVerticalAlignment::bottom);
            });
            const auto payload=encode_checkpoint(nested->checkpoint()); const auto file=directory/"nested-split-row.sqlite"; RecoveryStore store(file,nested); store.flush();
            const auto recovered=read_recovery(file)->checkpoint;
            require(payload[version_offset]==20 && encode_checkpoint(recovered)==payload,"Nested split recovery changed complete graph bytes");
            const auto& table=find_table(*recovered.state,child);
            require(find_story(*recovered.state,find_table(*recovered.state,parent).cells.front()).vertical_alignment==CellVerticalAlignment::bottom,"Recovery lost continued cell bottom alignment");
            require(table_cell_extents(find_table(*recovered.state,parent)).front().rows==2 && table_row_height(find_table(*recovered.state,parent),0).allow_split,"Recovery lost connected spanning owner/permission");
            require(table.header_rows==1 && table.column_widths==std::vector<Twips>{1200,1800} && table_row_height(table,2).value==500 && find_paragraph(*recovered.state,text).text=="Nested source","Nested continuation properties/text were lost on reopen");
            nested->undo(); store.flush(); require(read_recovery(file)->checkpoint.state->tables.empty(),"Nested fixture Undo did not recover atomically");
        }
        {
            auto options=std::make_shared<Document>(); ObjectId id=0; StoryId cell=0;
            options->edit("Options recovery",[&](Edit& edit) {
                id=edit.insert_table(body_story,0,1,2); cell=find_table(edit.state(),id).cells.front();
                auto p=find_table(edit.state(),id).properties; p.cell_margins={240,120,360,0}; edit.set_table_properties(id,p);
                edit.set_cell_options(cell,{false,true,true});
            });
            const auto payload=encode_checkpoint(options->checkpoint()); require(payload[version_offset]==21,"Cell options did not select v21");
            const auto file=directory/"cell-options.sqlite"; RecoveryStore store(file,options); store.flush();
            const auto recovered=read_recovery(file)->checkpoint;
            require(encode_checkpoint(recovered)==payload && find_story(*recovered.state,cell).cell_options==CellOptions{false,true,true},"v21 options did not roundtrip exactly");
            require(find_table(*recovered.state,id).properties.cell_margins==CellMargins{240,120,360,0},"v21 lost table-default margins");
            auto damaged=payload; damaged.back()=2; bool rejected=false;
            try { (void)decode_checkpoint(damaged); } catch(const std::invalid_argument&) { rejected=true; }
            require(rejected,"Malformed cell option flag was accepted");
            options->undo(); store.flush(); require(read_recovery(file)->checkpoint.state->tables.empty(),"Cell option history failed on reopen");
        }
        {
            auto frames=std::make_shared<Document>(); ObjectId frame=0,table=0; BookmarkId anchor=0;
            frames->edit("Table frame recovery",[&](Edit& edit) {
                anchor=edit.add_bookmark("frame",{{{1,0}},{{1,0}}}); frame=edit.add_anchored_object(AnchoredKind::text_box,anchor);
                table=edit.insert_table(find_object(edit.state(),frame).content,1,1,2);
            });
            const auto file=directory/"floating-placement.sqlite"; RecoveryStore store(file,frames); store.flush();
            const FrameGeometry moved{-200,360,3600,2400,Wrap::square,3};
            frames->edit("Move frame",[&](Edit& edit) { edit.set_object_placement(frame,anchor,moved); }); store.flush();
            const auto recovered=read_recovery(file)->checkpoint;
            require(find_object(*recovered.state,frame).geometry==moved && find_table(*recovered.state,table).columns==2,"Recovery lost floating placement or table content");
            require(encode_checkpoint(recovered)==encode_checkpoint(frames->checkpoint()),"Existing checkpoint fields did not roundtrip placement exactly");
            frames->undo(); store.flush(); require(encode_checkpoint(read_recovery(file)->checkpoint)==encode_checkpoint(frames->checkpoint()),"Placement Undo did not recover");
            require(find_object(*frames->snapshot(),frame).geometry==FrameGeometry{},"Placement Undo lost original frame");
        }
        std::cout << "PASS full graph/v1-v21 codec, background publication, stale writer, rollback, corruption fallback and reopen\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
