// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/document.h>
#include <array>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
template<class Exception,class Action> void rejects(Action action) {
    try { action(); } catch(const Exception&) { return; }
    throw std::runtime_error("Expected invalid floating placement to reject");
}
}
// Positioning is authored once, independently of paint/layout. All three kinds
// share existing frames and history; the table keeps its ordinary owning story.
int main() {
 try {
    Document document; ObjectId image=0,frame=0,tail=0,table=0,note=0; BookmarkId first=0,last=0,inside=0,descendant=0,range=0;
    document.edit("Floating fixture",[&](Edit& edit) {
        edit.insert({1,0},"Body text");
        first=edit.add_bookmark("first",{{{1,0}},{{1,0}}}); last=edit.add_bookmark("last",{{{1,9}},{{1,9}}});
        range=edit.add_bookmark("range",{{{1,0}},{{1,4}}});
        const std::array<std::uint8_t,4> pixel{20,40,60,255};
        image=edit.add_image(first,{},1,1,pixel); frame=edit.add_anchored_object(AnchoredKind::text_box,first);
        const auto story=find_object(edit.state(),frame).content; const auto paragraph=find_story(edit.state(),story).blocks.front().id;
        inside=edit.add_bookmark("inside",{{{paragraph,0}},{{paragraph,0}}});
        table=edit.insert_table(story,1,1,2);
        const auto cell=find_story(edit.state(),find_table(edit.state(),table).cells.front()).blocks.front().id;
        edit.insert({cell,0},"Table text"); descendant=edit.add_bookmark("descendant",{{{cell,0}},{{cell,0}}});
        tail=edit.link_text_box(frame,last,{}); note=edit.add_anchored_object(AnchoredKind::footnote,first);
    });
    const auto original=document.snapshot(); const auto pixels=find_object(*original,image).image;
    const FrameGeometry moved{-300,420,3200,1800,Wrap::square,7};
    document.edit("Move table frame",[&](Edit& edit) { edit.set_object_placement(frame,last,moved); });
    const auto placed=document.snapshot(); const auto& object=find_object(*placed,frame);
    require(object.anchor==last && object.geometry==moved && object.next_frame==tail,"Frame placement lost anchor/geometry/linked flow");
    require(object.content==find_object(*original,frame).content && find_table(*placed,table).cells==find_table(*original,table).cells,"Placement cloned or moved table ownership");
    require(find_object(*placed,image).image==pixels && find_object(*placed,tail).geometry==FrameGeometry{},"Placement changed a sibling image/frame");
    document.edit("Same placement",[&](Edit& edit) { edit.set_object_placement(frame,last,moved); });
    require(document.snapshot()==placed,"Identical placement authored a revision");
    // Catch rejected edits inside the same transaction: no poisoned private draft
    // or partial placement may leak even when the caller handles the exception.
    document.edit("Invalid placement proposals",[&](Edit& edit) {
        rejects<std::invalid_argument>([&] { edit.set_object_placement(frame,inside,moved); });
        rejects<std::invalid_argument>([&] { edit.set_object_placement(frame,descendant,moved); });
        rejects<std::invalid_argument>([&] { edit.set_object_placement(tail,descendant,moved); });
        rejects<std::invalid_argument>([&] { edit.set_object_placement(frame,range,moved); });
        rejects<std::out_of_range>([&] { edit.set_object_placement(frame,999999,moved); });
        rejects<std::out_of_range>([&] { edit.set_object_placement(999999,last,moved); });
        auto invalid=moved; invalid.width=0;
        rejects<std::invalid_argument>([&] { edit.set_object_placement(frame,last,invalid); });
        invalid=moved; invalid.wrap=static_cast<Wrap>(99);
        rejects<std::invalid_argument>([&] { edit.set_object_placement(frame,last,invalid); });
        rejects<std::invalid_argument>([&] { edit.set_object_placement(note,last,moved); });
        validate_structure(edit.state());
    });
    require(document.snapshot()==placed,"Rejected placement changed revision/draft");
    document.undo(); require(find_object(*document.snapshot(),frame).geometry==FrameGeometry{} && find_object(*document.snapshot(),frame).anchor==first,"One Undo did not restore the complete placement");
    document.redo(); require(find_object(*document.snapshot(),frame).geometry==moved,"Redo lost placement");
    document.edit("Move image",[&](Edit& edit) { edit.set_object_placement(image,last,moved); });
    require(find_object(*document.snapshot(),image).image==pixels && find_object(*original,image).geometry==FrameGeometry{},"Image placement copied pixels or mutated a retained snapshot");
    document.undo(); require(find_object(*document.snapshot(),image).geometry==FrameGeometry{},"Image placement did not Undo");
    std::cout<<"PASS shared floating placement: image/table frame/linked text, anchors, cycles, no-op, snapshots and Undo/Redo\n";
    return 0;
 } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
