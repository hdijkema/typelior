// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/render.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <unordered_map>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Every body byte is emitted once even when page-local exclusions begin before
// the corresponding source anchor. Frame/note/footer stories remain independent.
void validate(const LayoutResult& layout) {
    require(layout.issues.empty(),"Margin-frame layout overflow");std::unordered_map<ParagraphId,std::size_t> consumed;PageRenderer renderer;
    for(const auto& page:layout.pages) {
        for(const auto& line:page.lines) if(line.story==body_story) {
            require(consumed[line.paragraph]==line.first,"Margin wrapping skipped or duplicated body source");consumed[line.paragraph]=line.last;
            const auto& text=find_paragraph(*layout.document,line.paragraph).text;
            if(line.last<text.size() && (text[line.last]=='\n' || text[line.last]=='\f')) ++consumed[line.paragraph];
            for(const auto& frame:page.frames) {
                const auto& g=find_object(*layout.document,frame.object).geometry;if(g.wrap!=Wrap::square) continue;
                if(line.first!=line.last && line.top<frame.top+frame.height+g.wrap_bottom && line.top+line.height>frame.top-g.wrap_top)
                    require(line.left+line.width<=frame.left-g.wrap_left+.001 || line.left>=frame.left+frame.width+g.wrap_right-.001,"Body ink intersects margin frame exclusion");
            }
        }
        for(const auto& frame:page.frames) {
            const auto& g=find_object(*layout.document,frame.object).geometry;
            require(std::abs(frame.left-layout.document->page.margin_left-g.x)<.001 && std::abs(frame.top-layout.document->page.margin_top-g.y)<.001,"Frame did not use physical page margins");
        }
        for(const auto& line:page.lines) if(find_story(*layout.document,line.story).kind==StoryKind::text_box) {
            require(line.horizontal_clip && line.vertical_clip,"Frame text lacks shared clips");
            auto uncut=line;uncut.vertical_clip.reset();uncut.horizontal_clip.reset();uncut.clip_to_line=false;
            const auto ink=renderer.ink_bounds(uncut);
            if(ink) require(ink->y+ink->height<=line.vertical_clip->bottom+.001,"Frame text ink was silently clipped below its fixed extent");
        }
    }
    for(const auto& block:find_story(*layout.document,body_story).blocks) {
        require(block.kind==BlockKind::paragraph,"Supply a paragraph-only margin-frame fixture");
        require(consumed[block.id]==find_paragraph(*layout.document,block.id).text.size(),"Margin flow lost paragraph tail");
    }
}
// Retained source and page geometry, independent of regenerated object IDs.
void same(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size(),"Margin roundtrip changed physical pages");
    for(std::size_t p=0;p<a.pages.size();++p) {
        require(a.pages[p].lines.size()==b.pages[p].lines.size() && a.pages[p].frames.size()==b.pages[p].frames.size(),"Margin roundtrip lost story occurrences");
        for(std::size_t n=0;n<a.pages[p].lines.size();++n) {
            const auto& x=a.pages[p].lines[n];const auto& y=b.pages[p].lines[n];
            require(x.left==y.left && x.top==y.top && x.width==y.width && x.height==y.height && x.baseline==y.baseline,"Margin roundtrip changed line placement");
        }
    }
}
// Reproduce a source paragraph that starts before the sidebar page. A late
// vertical displacement avoids overlap but is still wrong: text must use the band.
void continuation() {
    Document document;ParagraphId body=0;ObjectId box=0;
    document.edit("Cross-page margin exclusion",[&](Edit& edit) {
        edit.set_page({10000,14000,700,700,700,700});std::string lead;
        for(int n=0;n<35;++n) {if(n) lead+='\n';lead+="Lead";}
        edit.insert({1,0},lead);std::string text;
        for(int n=0;n<30;++n) text+="Continuation must use the sidebar band on its following physical page. ";
        body=edit.append_paragraph(text);const auto anchor=edit.append_paragraph("Anchor follows the long source paragraph.");
        const auto mark=edit.add_bookmark("SideAnchor",{{{anchor,0}},{{anchor,0}}});
        FrameGeometry g;g.relative_to_margin=true;g.x=5000;g.y=55;g.width=3200;g.height=3500;g.wrap=Wrap::square;g.wrap_left=180;g.wrap_right=180;
        box=edit.add_anchored_object(AnchoredKind::text_box,mark,g);
        const auto story=find_object(edit.state(),box).content;edit.insert({find_story(edit.state(),story).blocks.front().id,0},"Owned sidebar.");
        std::vector<ParagraphId> ids;for(const auto& p:edit.state().paragraphs) ids.push_back(p->id);
        for(auto id:ids) {auto style=find_paragraph(edit.state(),id).style;style.character.size=200;style.layout.line_spacing={LineSpacingRule::exact,240};edit.set_style(id,style);}
    });
    typelior::FontCatalog fonts(false);fonts.ensure_document(document.snapshot());const auto layout=layout_document(document.snapshot(),fonts.bindings());validate(layout);
    bool first=false,wrapped=false;
    for(std::size_t n=0;n<layout.pages.size();++n) {
        const auto& page=layout.pages[n];for(const auto& line:page.lines) if(line.paragraph==body) {
            if(n==0) first=true;
            if(n>0 && line.first>0) for(const auto& frame:page.frames) if(frame.object==box && line.top<frame.top+frame.height) wrapped=true;
        }
    }
    require(first && wrapped,"A cross-page paragraph was displaced below the sidebar instead of wrapping beside it");
}
// An end-of-paragraph anchor must follow its final line, not the paragraph's
// first physical occurrence. No wrapping makes the expected source page explicit.
void end_anchor() {
    Document document;std::size_t length=0;
    document.edit("End anchor",[&](Edit& edit) {
        edit.set_page({10000,14000,700,700,700,700});std::string text;
        for(int n=0;n<75;++n) {if(n) text+='\n';text+="Source line";}
        length=text.size();edit.insert({1,0},text);
        const auto mark=edit.add_bookmark("EndAnchor",{{{1,length}},{{1,length}}});
        FrameGeometry g;g.relative_to_margin=true;g.x=5000;g.y=55;g.width=3200;g.height=1000;g.wrap=Wrap::none;
        edit.add_anchored_object(AnchoredKind::text_box,mark,g);
    });
    typelior::FontCatalog fonts(false);fonts.ensure_document(document.snapshot());const auto layout=layout_document(document.snapshot(),fonts.bindings());
    std::size_t frame_page=0,last_page=0;bool found=false;
    for(std::size_t p=0;p<layout.pages.size();++p) {
        if(!layout.pages[p].frames.empty()) {frame_page=p;found=true;}
        for(const auto& line:layout.pages[p].lines) if(line.paragraph==1 && line.last==length) last_page=p;
    }
    require(found && last_page>0 && frame_page==last_page,"End anchor was assigned to the paragraph's first page");
}
// The same explicit-path harness accepts synthetic or ignored private input.
// It never touches the user's preferences, Word, clipboard or recovery store.
void qualify(const std::filesystem::path& input,const std::filesystem::path& output) {
    auto document=std::make_shared<Document>(import_docx(typelior::read_docx_file(input)).checkpoint);
    const auto original=document->snapshot();typelior::FontCatalog fonts(true);fonts.ensure_document(original);
    const auto layout=layout_document(original,fonts.bindings());validate(layout);
    std::vector<FrameGeometry> geometry;
    for(const auto& object:original->objects) if(object.geometry.relative_to_margin) geometry.push_back(object.geometry);
    require(geometry.size()==2 && original->auto_hyphenation,"Margin frames or authored hyphenation policy missing");
    for(const auto& g:geometry) require(g.flip_horizontal && g.background==0xebf1de && g.border.color==0 && g.border.width==20,"Reflected themed rectangle appearance changed");
    std::size_t visible=0;bool preceding=false;
    for(const auto& page:layout.pages) for(const auto& frame:page.frames) {
        ++visible;const auto& object=find_object(*original,frame.object);
        const auto anchor=std::find_if(original->bookmarks.begin(),original->bookmarks.end(),[&](const auto& value) {return value.id==object.anchor;})->range.first.position;
        const auto owner=std::find_if(page.lines.begin(),page.lines.end(),[&](const auto& line) {return line.story==body_story && line.paragraph==anchor.paragraph;});
        require(owner!=page.lines.end(),"Margin frame detached from its anchor page");
        for(const auto& line:page.lines) if(line.story==body_story && line.top<owner->top && line.top<frame.top+frame.height && line.top+line.height>frame.top) preceding=true;
    }
    require(visible==2 && preceding,"Fixture did not exercise exclusions before source anchors");
    const auto bytes=typelior::encode_checkpoint(document->checkpoint());const auto recovered=typelior::decode_checkpoint(bytes);
    require(typelior::encode_checkpoint(recovered)==bytes,"Margin recovery changed authored policy");same(layout,layout_document(recovered.state,fonts.bindings()));
    auto state=recovered.state;PageRenderer renderer;
    for(int cycle=0;cycle<3;++cycle) {
        state=import_docx(export_docx(state).bytes).checkpoint.state;
        require(state->auto_hyphenation && state->objects.size()==original->objects.size() && state->paragraphs.size()==original->paragraphs.size(),"Margin DOCX lost source ownership");
        std::vector<FrameGeometry> saved;for(const auto& object:state->objects) if(object.geometry.relative_to_margin) saved.push_back(object.geometry);
        require(saved==geometry,"Margin DOCX changed authored frame geometry");fonts.ensure_document(state);
        const auto next=layout_document(state,fonts.bindings());validate(next);same(layout,next);
        for(std::size_t page=0;page<layout.pages.size();++page) {
            const auto a=renderer.rasterize(layout,page,0,0,600,850,.05),b=renderer.rasterize(next,page,0,0,600,850,.05);
            require(a.rgb==b.rgb,"Margin DOCX changed page pixels");
        }
    }
    document->edit("Edit every independent story",[](Edit& edit) {
        std::vector<ParagraphId> ids;for(const auto& story:edit.state().stories) if(!story.blocks.empty()) ids.push_back(story.blocks.front().id);
        for(auto id:ids) {const auto size=find_paragraph(edit.state(),id).text.size();edit.insert({id,size}," edit");}
    });
    document->undo();require(document->snapshot()->paragraphs==original->paragraphs,"Story Undo changed original source");document->redo();
    const auto edited=import_docx(export_docx(document->snapshot()).bytes).checkpoint;
    const auto edit_recovery=typelior::decode_checkpoint(typelior::encode_checkpoint(edited));fonts.ensure_document(edit_recovery.state);
    validate(layout_document(edit_recovery.state,fonts.bindings()));
    document->undo();
    document->edit("Move margin-relative sidebar",[](Edit& edit) {
        const auto object=std::find_if(edit.state().objects.begin(),edit.state().objects.end(),[](const auto& value) {return value.geometry.relative_to_margin;});
        auto placement=object->geometry;placement.x+=20;placement.y+=20;edit.set_object_placement(object->id,object->anchor,placement);
    });
    const auto moved=layout_document(document->snapshot(),fonts.bindings());validate(moved);document->undo();
    std::filesystem::create_directories(output);renderer.write_pdf(layout,output/"margin-frames.pdf");
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply explicit read-only DOCX and owned output directory");continuation();end_anchor();qualify(argv[1],argv[2]);std::cout<<"PASS margin sidebars, preceding flow, notes/footer, story edits, physical origin, recovery and three DOCX generations\n";}
    catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
