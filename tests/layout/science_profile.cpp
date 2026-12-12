// SPDX-License-Identifier: LGPL-3.0-or-later
#include "docx_files.h"
#include "checkpoint_codec.h"
#include "font_catalog.h"
#include <turjan/render.h>
#include <turjan/text_editor.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <iostream>
using namespace turjan;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
// Derived identifiers may change across DOCX; actual source and ink must not.
void same(const LayoutResult& a,const LayoutResult& b) {
    require(a.pages.size()==b.pages.size(),"Science save changed page count");
    for(std::size_t p=0;p<a.pages.size();++p) {
        require(a.pages[p].lines.size()==b.pages[p].lines.size(),"Science save changed line count");
        for(std::size_t n=0;n<a.pages[p].lines.size();++n) {
            const auto& x=a.pages[p].lines[n];const auto& y=b.pages[p].lines[n];
            require(x.left==y.left && x.top==y.top && x.width==y.width && x.height==y.height && x.baseline==y.baseline && x.rules==y.rules,"Science save changed formula/wrap geometry");
        }
    }
}
// Verify real square exclusions and original UTF-8 byte coverage, including page
// continuations. A picture placement line is geometry, not duplicated source text.
void flow(const LayoutResult& layout) {
    require(layout.issues.empty(),"Science layout reported overflow");
    std::unordered_map<ParagraphId,std::size_t> consumed;
    for(const auto& page:layout.pages) for(const auto& line:page.lines) {
        if(line.first==line.last && !line.images.empty()) continue;
        const auto& paragraph=find_paragraph(*layout.document,line.paragraph);
        require(consumed[line.paragraph]==line.first,"Wrapped flow skipped or duplicated source bytes");
        consumed[line.paragraph]=line.last;
        if(line.last<paragraph.text.size() && (paragraph.text[line.last]=='\n' || paragraph.text[line.last]=='\f')) ++consumed[line.paragraph];
        for(const auto& image:page.lines) if(image.first==image.last && !image.images.empty()) {
            const auto& object=find_object(*layout.document,image.images.front().object);
            if(object.geometry.wrap!=Wrap::square || line.first==line.last) continue;
            const auto& g=object.geometry;
            if(line.top<image.top+image.height+g.wrap_bottom && line.top+line.height>image.top-g.wrap_top)
                require(line.left+line.width<=image.left-g.wrap_left+.001 || line.left>=image.left+image.width+g.wrap_right-.001,"Text intersects square picture exclusion");
        }
    }
    for(const auto& p:layout.document->paragraphs) require(consumed[p->id]==p->text.size(),"Wrapped flow lost the paragraph tail");
}
// Work only on explicitly supplied packages and fixture-owned state. Both native
// rendering backends consume the same generated formula outlines and rules.
void qualify(const std::filesystem::path& input,const std::filesystem::path& output) {
    auto imported=import_docx(typelior::read_docx_file(input));auto document=std::make_shared<Document>(imported.checkpoint);
    const auto original=document->snapshot();typelior::FontCatalog fonts(true);fonts.ensure_document(original);
    auto layout=layout_document(original,fonts.bindings());flow(layout);
    std::vector<MathNode> expressions;
    for(const auto& object:original->objects) if(object.math) {
        expressions.push_back(*object.math);
        if(object.math->kind!=MathKind::display_equation) continue;
        const auto anchor=std::find_if(original->bookmarks.begin(),original->bookmarks.end(),[&](const auto& value) {return value.id==object.anchor;})->range.first.position;
        const auto& p=find_paragraph(*original,anchor.paragraph);if(p.text!=note_reference_character) continue;
        const auto& style=p.style.layout;
        const auto left=original->page.margin_left+style.left_indent+style.first_line_indent;
        const auto right=original->page.width-original->page.margin_right-style.right_indent;
        for(const auto& page:layout.pages) for(const auto& line:page.lines) if(line.paragraph==p.id)
            require(std::abs(line.left-(left+right-line.width)/2)<.001,"Default display equation was not centered in its paragraph");
    }
    require(!expressions.empty(),"No structured mathematical expression");
    auto linked=std::find_if(original->objects.begin(),original->objects.end(),[](const auto& object) {return !object.external_image.empty();});
    require(linked!=original->objects.end() && !linked->image,"External image was dropped or invented pixels");
    const auto uri=linked->external_image;
    for(const auto& [family,alternative]:original->font_alternates) {
        if(std::find(fonts.families().begin(),fonts.families().end(),family)!=fonts.families().end()) continue;
        CharacterStyle request;request.family=family;
        // Unused unavailable alternatives do not require bytes. Used fallback
        // bindings retain the original family identity in the immutable job.
        const auto bindings=fonts.bindings();const auto binding=std::find_if(bindings.begin(),bindings.end(),[&](const auto& value) {return value.family==family;});
        if(binding!=bindings.end()) require(fonts.load(request).family==family,"Font fallback rewrote authored family");
    }

    auto encoded=typelior::encode_checkpoint(document->checkpoint());auto recovered=typelior::decode_checkpoint(encoded);
    require(typelior::encode_checkpoint(recovered)==encoded,"Science recovery changed authored semantics");
    same(layout,layout_document(recovered.state,fonts.bindings()));
    PageRenderer renderer;std::filesystem::create_directories(output);renderer.write_pdf(layout,output/"science.pdf");
    auto state=recovered.state;
    for(int cycle=0;cycle<3;++cycle) {
        state=import_docx(export_docx(state).bytes).checkpoint.state;
        std::vector<MathNode> saved;for(const auto& object:state->objects) if(object.math) saved.push_back(*object.math);
        require(state->font_alternates==original->font_alternates,"DOCX save lost font alternative policy");
        require(saved==expressions,"DOCX save flattened or changed mathematical semantics");
        const auto image=std::find_if(state->objects.begin(),state->objects.end(),[](const auto& object) {return !object.external_image.empty();});
        require(image!=state->objects.end() && image->external_image==uri && !image->image,"DOCX changed external picture ownership");
        fonts.ensure_document(state);const auto next=layout_document(state,fonts.bindings());flow(next);same(layout,next);
        const auto a=renderer.rasterize(layout,0,0,0,600,850,.05);
        const auto b=renderer.rasterize(next,0,0,0,600,850,.05);
        require(a.rgb==b.rgb,"DOCX save changed formula or linked-image pixels");
    }
    const auto equation=std::find_if(original->objects.begin(),original->objects.end(),[](const auto& object) {return bool(object.math);});
    const auto id=equation->id;auto modified=*equation->math;
    std::function<bool(MathNode&)> change=[&](MathNode& node) {
        if(node.kind==MathKind::text) {node.text+="z";return true;}
        for(auto& child:node.children) if(change(child)) return true;return false;
    };
    require(change(modified),"Expression has no editable leaf");
    document->edit("Edit structured expression",[&](Edit& edit) {edit.set_math(id,modified);});
    require(*find_object(*document->snapshot(),id).math==modified,"Formula edit failed");document->undo();
    require(*find_object(*document->snapshot(),id).math==*equation->math,"Formula Undo changed original tree");document->redo();
    auto changed=typelior::decode_checkpoint(typelior::encode_checkpoint(document->checkpoint()));
    require(*find_object(*changed.state,id).math==modified,"Edited formula recovery lost structure");document->undo();
    const auto anchor=std::find_if(original->bookmarks.begin(),original->bookmarks.end(),[&](const auto& value) {return value.id==equation->anchor;})->range.first.position;
    TextEditor editor(document);editor.select({{anchor},{anchor}});editor.erase_forward();
    require(document->snapshot()->objects.size()+1==original->objects.size(),"Atomic formula deletion damaged another object");document->undo();
    // A long anchor paragraph must reflow from the correct original offset when
    // leaving the image's page. Following pages get their full usable width.
    const auto first=original->paragraphs.front();
    if(first->style.layout.suppress_auto_hyphens && first->style_definition) {
        document->edit("Cancel inherited hyphen suppression",[&](Edit& edit) {auto style=first->style;style.layout.suppress_auto_hyphens=false;style.layout_origin=StyleOrigin::direct;edit.set_style(first->id,style);});
        const auto saved=import_docx(export_docx(document->snapshot()).bytes).checkpoint.state;
        require(!saved->paragraphs.front()->style.layout.suppress_auto_hyphens,"Explicit false inherited true after save");document->undo();
    }
    const auto picture_anchor=std::find_if(original->bookmarks.begin(),original->bookmarks.end(),[&](const auto& value) {return value.id==linked->anchor;})->range.first.position;
    const auto source=find_paragraph(*original,picture_anchor.paragraph).text;
    document->edit("Stress wrapped page continuation",[&](Edit& edit) {
        std::string extra;for(int n=0;n<200;++n) extra+="Wrapped continuation input with complete canonical source coverage. ";
        edit.insert({picture_anchor.paragraph,source.size()},extra);
    });
    const auto continued=layout_document(document->snapshot(),fonts.bindings());flow(continued);
    require(continued.pages.size()>layout.pages.size(),"Wrapped paragraph did not cross pages");
    document->undo();require(document->snapshot()->paragraphs==original->paragraphs,"Wrap stress Undo changed original source");
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply an explicit read-only DOCX and owned output directory");qualify(argv[1],argv[2]);std::cout<<"PASS structured math, offline image wrapping, page continuation, history/recovery and three strict generations\n";}
    catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
