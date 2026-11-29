// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/fields.h>
#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

using namespace fltk_writer;
using Id = std::uint64_t;

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

enum class StoryKind { body, cell, box, note };
enum class ObjectKind { table, image, frame, footnote };
enum class Wrap { none, square };
struct Story { Id id; StoryKind kind; Id owner; std::vector<ParagraphId> paragraphs; };
struct Object {
    Id id;
    ObjectKind kind;
    BookmarkId anchor;
    std::vector<Id> stories;
    std::size_t rows = 0, columns = 0;
    Twips width = 1440, height = 720, x = 0, y = 0;
    Wrap wrap = Wrap::none;
    int z_order = 0;
    Id next_frame = 0;
};

// Research-only topology over real immutable writer paragraphs/bookmarks. No
// text is copied here and this graph is NOT an application/engine sidecar API.
struct Graph {
    std::vector<Story> stories;
    std::vector<Object> objects;
    void validate(const DocumentState& document) const;
};

// Resolve ownership, anchor scope and directed flow before allowing a candidate
// graph. This checks schema boundaries, not layout, spans, wrapping or pagination.
void Graph::validate(const DocumentState& document) const {
    std::unordered_map<Id, const Story*> story;
    std::unordered_map<Id, const Object*> object;
    std::unordered_map<ParagraphId, Id> membership;
    std::unordered_map<BookmarkId, const Bookmark*> bookmarks;
    for (const auto& b : document.bookmarks) bookmarks.emplace(b.id, &b);
    std::size_t bodies = 0;
    for (const auto& s : stories) {
        require(story.emplace(s.id, &s).second, "Duplicate story ID");
        require(!s.paragraphs.empty(), "A story needs an initial paragraph");
        if (s.kind == StoryKind::body) { ++bodies; require(s.owner == 0, "Body cannot have an owner"); }
        for (const auto p : s.paragraphs) {
            require(membership.emplace(p, s.id).second, "Paragraph belongs to two stories");
            require(std::any_of(document.paragraphs.begin(), document.paragraphs.end(),
                               [&](const auto& item) { return item->id == p; }), "Unknown story paragraph");
        }
    }
    require(bodies == 1 && membership.size() == document.paragraphs.size(), "Incomplete paragraph partition");
    for (const auto& o : objects) require(object.emplace(o.id, &o).second, "Duplicate object ID");
    for (const auto& b : document.bookmarks)
        require(membership.at(b.range.first.position.paragraph) == membership.at(b.range.last.position.paragraph),
                "A bookmark cannot accidentally span unrelated stories");
    for (const auto& o : objects) {
        require(bookmarks.contains(o.anchor), "Missing object anchor");
        require(o.width > 0 && o.height > 0, "Nonpositive object geometry");
        require(o.wrap == Wrap::none || o.wrap == Wrap::square, "Unknown wrap policy");
        StoryKind required = StoryKind::box;
        if (o.kind == ObjectKind::table) {
            require(o.rows && o.columns && o.rows <= std::numeric_limits<std::size_t>::max() / o.columns,
                    "Invalid table dimensions");
            require(o.stories.size() == o.rows * o.columns, "Table cell/story count differs");
            required = StoryKind::cell;
        } else if (o.kind == ObjectKind::image) require(o.stories.empty(), "Image cannot own text");
        else if (o.kind == ObjectKind::footnote) {
            required = StoryKind::note;
            require(o.stories.size() == 1, "Footnote needs one note story");
        } else require(o.stories.size() == 1, "Text frame needs one content story");
        for (auto id : o.stories) {
            require(story.contains(id) && story.at(id)->kind == required, "Wrong child-story role");
            require(story.at(id)->owner == o.id || o.kind == ObjectKind::frame, "Story has the wrong owner");
        }
        if (o.kind != ObjectKind::frame) require(o.next_frame == 0, "Only frames can link flow");
    }
    for (const auto& start : stories) {
        const Story* s = &start;
        std::unordered_set<Id> visited;
        while (s->kind != StoryKind::body) {
            require(visited.insert(s->id).second, "Cycle in nested story ownership");
            require(object.contains(s->owner), "Orphan child story");
            const auto* owner = object.at(s->owner);
            require(std::find(owner->stories.begin(), owner->stories.end(), s->id) != owner->stories.end(),
                    "Owner does not reference child story");
            const auto* anchor = bookmarks.at(owner->anchor);
            s = story.at(membership.at(anchor->range.first.position.paragraph));
        }
    }
    for (const auto& s : stories) {
        if (s.kind != StoryKind::box) continue;
        std::unordered_set<Id> frames, incoming;
        for (const auto& o : objects) {
            if (o.kind != ObjectKind::frame || o.stories.front() != s.id) continue;
            frames.insert(o.id);
            if (o.next_frame) {
                require(object.contains(o.next_frame), "Unknown next frame");
                const auto* next = object.at(o.next_frame);
                require(next->kind == ObjectKind::frame && next->stories.front() == s.id, "Flow crosses stories");
                require(incoming.insert(o.next_frame).second, "Two frames feed the same successor");
            }
        }
        require(frames.contains(s.owner), "Flow owner must be a frame");
        Id current = s.owner;
        std::unordered_set<Id> visited;
        while (current) {
            require(visited.insert(current).second, "Cycle in linked text boxes");
            current = object.at(current)->next_frame;
        }
        require(visited == frames && !incoming.contains(s.owner), "Disconnected text-frame flow");
    }
}

// Expected structural rejection is a passing negative scenario, never reported
// as implemented object editing or layout support in the production engine.
template<class Action>
void rejects(Action action) {
    try { action(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error("Invalid topology was accepted");
}

// Use real core snapshots, field evaluation and anchor transforms for the text
// boundary, while candidate story topology remains isolated research metadata.
void probe() {
    Document doc;
    ParagraphId cell1 = 0, cell2 = 0, box = 0, note = 0;
    BookmarkId anchor = 0, review = 0;
    FieldId page = 0;
    doc.edit("Synthetic rich structure", [&](Edit& e) {
        e.insert({1, 0}, "Body paragraph with anchored objects");
        cell1 = e.append_paragraph("Cell A");
        cell2 = e.append_paragraph("Cell B");
        box = e.append_paragraph("A single story flows through two text boxes");
        note = e.append_paragraph("Footnote text");
        anchor = e.add_bookmark("object-anchor", {{{1, 5}}, {{1, 5}}});
        review = e.add_bookmark("review-range", {{{1, 0}}, {{1, 14}}});
        page = e.add_field(FieldKind::page, {{box, 0}});
    });
    Graph graph{{{10, StoryKind::body, 0, {1}}, {11, StoryKind::cell, 100, {cell1}},
                 {12, StoryKind::cell, 100, {cell2}}, {13, StoryKind::box, 102, {box}},
                 {14, StoryKind::note, 104, {note}}},
                {{100, ObjectKind::table, anchor, {11, 12}, 1, 2},
                 {101, ObjectKind::image, anchor, {}, 0, 0, 1440, 720, 500, 0, Wrap::square, 2},
                 {102, ObjectKind::frame, anchor, {13}, 0, 0, 1800, 1200, 0, 500, Wrap::square, 3, 103},
                 {103, ObjectKind::frame, anchor, {13}, 0, 0, 1800, 1200, 0, 1900, Wrap::square, 3},
                 {104, ObjectKind::footnote, anchor, {14}}}};
    graph.validate(*doc.snapshot());
    const auto frozen = doc.snapshot();
    doc.edit("Move anchors", [](Edit& e) { e.insert({1, 0}, "New "); });
    graph.validate(*doc.snapshot());
    require(doc.snapshot()->bookmarks[0].range.first.position.byte_offset == 9, "Float anchor lost text attachment");
    doc.undo();
    require(doc.snapshot()->bookmarks[0].range.first.position.byte_offset == 5, "Undo lost object anchor");
    require(doc.snapshot()->bookmarks[1].id == review && frozen->paragraphs[3]->id == box, "Review/story identity changed");
    FieldLayout layout{doc.snapshot()->revision, 4, {2, 2}, {}};
    require(evaluate_field(*doc.snapshot(), page, &layout).text == "2", "Field in text-box story lost occurrence");
    layout.occurrence = {3, 3};
    require(evaluate_field(*doc.snapshot(), page, &layout).text == "3", "Linked-frame occurrence not independent");
    auto invalid = graph;
    invalid.objects[3].next_frame = 102;
    rejects([&] { invalid.validate(*doc.snapshot()); });
    invalid = graph;
    invalid.stories[2].paragraphs.push_back(cell1);
    rejects([&] { invalid.validate(*doc.snapshot()); });
    invalid = graph;
    invalid.objects[0].columns = 3;
    rejects([&] { invalid.validate(*doc.snapshot()); });
    // Critical rejected design: an app-side graph cannot share core undo authority.
    ParagraphId extra = 0;
    doc.edit("Extend cell", [&](Edit& e) { extra = e.append_paragraph("Second cell paragraph"); });
    auto extended = graph;
    extended.stories[1].paragraphs.push_back(extra);
    extended.validate(*doc.snapshot());
    doc.undo();
    rejects([&] { extended.validate(*doc.snapshot()); });
    graph.validate(*doc.snapshot());
    std::cout << "PASS table/cell, image/frame anchors, linked boxes, note, review and field schema probes\n"
              << "CONFIRMED: topology must join DocumentState/history before production; external sidecar rejected\n";
}

// The executable is an isolated schema experiment, not a second editor model.
int main() {
    try { probe(); return 0; }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
