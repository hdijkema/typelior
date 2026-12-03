// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include <fltk_ribbon/ribbon.h>
#include <FL/Fl_RGB_Image.H>
#include <stdexcept>
#include <algorithm>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
// Copy actual raster pixels, independently of transient image addresses.
std::vector<unsigned char> pixels(Fl_Image* image) {
    auto* rgb=dynamic_cast<Fl_RGB_Image*>(image);
    require(rgb && rgb->array && rgb->d()==3,"Ribbon style has no canonical RGB preview");
    return {rgb->array,rgb->array+rgb->data_w()*rgb->data_h()*3};
}
}
// Exercise the real heading tile and definition/history path without documents,
// system clipboard or user preferences. The synthetic changes are all undone.
void Application::test_style_gallery() {
#ifdef TYPELIOR_PAGED_PREVIEW
    typelior::StylePreview fitted(false);
    auto sample_style=typelior::preset_style(typelior::ParagraphPreset::heading1);
    fitted.update(sample_style,80,60,1.f,"Heading 1",true);
    const auto fitted_pixels=pixels(fitted.image());
    int top=60,bottom=0;
    for(int y=0;y<60;++y) for(int x=0;x<80;++x) {
        const auto offset=static_cast<std::size_t>((y*80+x)*3);
        if(fitted_pixels[offset]<200) { top=std::min(top,y); bottom=std::max(bottom,y); }
    }
    require(top<=bottom && bottom-top<30,"Narrow gallery broke a heading name into multiple lines");
    const auto key=typelior::preset_definition(typelior::ParagraphPreset::heading2).key;
    auto* tile=gallery_item(key); require(tile,"Heading 2 is missing from the ribbon");
    const auto paragraph=active_->selected_paragraph(); StyleId id=0;
    const bool registered=document_->edit("Gallery fixture",[&](Edit& edit) {
        for(const auto& style:edit.state().styles) if(style.key==key) id=style.id;
        if(!id) id=edit.add_named_style(typelior::preset_definition(typelior::ParagraphPreset::heading2));
        edit.apply_named_style(paragraph,id);
    });
    status(); const auto before=pixels(tile->image());
    document_->edit("Changed heading appearance",[&](Edit& edit) {
        auto style=find_named_style(edit.state(),id);
        style.character.family="Liberation Mono"; style.character.size=360; style.character.color=0xE02020;
        style.character.underline=TextLine::single; style.character.tracking=10;
        edit.update_named_style(style);
    });
    status(); const auto after=pixels(tile->image());
    require(before!=after && find_paragraph(*document_->snapshot(),paragraph).style.character.color==0xE02020,
            "Heading edit changed the document but not its ribbon sample");
    std::size_t red=0;
    for(std::size_t i=0;i<after.size();i+=3) if(after[i]>after[i+1]+30 && after[i]>after[i+2]+30) ++red;
    require(red>10,"Ribbon sample ignored the heading's authored text color");
    auto* unchanged=tile->image();
    document_->edit("Typing only",[&](Edit& edit) { edit.insert({paragraph,0},"cache"); });
    status(); require(tile->image()==unchanged && pixels(tile->image())==after,"Typing rebuilt an unchanged ribbon preview");
    document_->undo(); document_->undo(); status();
    require(pixels(tile->image())==before,"Heading Undo did not restore the ribbon sample");
    document_->redo(); status(); require(pixels(tile->image())==after,"Heading Redo did not restore the ribbon sample");
    document_->undo();
    StyleId base=0;
    document_->edit("Gallery base fixture",[&](Edit& edit) {
        NamedStyle style; style.key="gallery-base-fixture"; style.name="Gallery base fixture";
        style.character.color=0x208020; base=edit.add_named_style(style);
        auto child=find_named_style(edit.state(),id); child.based_on=base; child.character.color.reset(); edit.update_named_style(child);
    });
    status(); const auto inherited=pixels(tile->image());
    document_->edit("Changed inherited ink",[&](Edit& edit) {
        auto style=find_named_style(edit.state(),base); style.character.color=0x2040D0; edit.update_named_style(style);
    });
    status(); require(pixels(tile->image())!=inherited,"Changing a base style did not refresh its descendant tile");
    document_->undo(); document_->undo(); status();
    require(pixels(tile->image())==before,"Inherited style history did not restore the ribbon sample");
    const int width=tile->w(),height=tile->h();
    tile->resize(tile->x(),tile->y(),width+25,height); refresh_style_previews();
    require(tile->image()->w()==width+17,"Expanded gallery did not rerender at its new tile width");
    tile->resize(tile->x(),tile->y(),width,height); refresh_style_previews();
    if(registered) document_->undo();
    status();
#endif
}
