// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/render.h>
#include <turjan/docx.h>
#include <turjan/text_editor.h>
#include "../../src/checkpoint_codec.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <set>
using namespace turjan;
namespace {
void require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
// Keep ownership/history/interchange assertions independent of viewport paint.
void qualify(const std::vector<FontBinding>& fonts,const std::filesystem::path& output) {
    auto document=std::make_shared<Document>();StoryId header=0;ParagraphId text=0;ObjectId image=0;
    const std::array<std::uint8_t,16> pixels{255,0,0,255,0,255,0,255,0,0,255,255,0,0,0,0};
    document->edit("Header and inline image",[&](Edit& edit) {
        auto page=edit.state().page;page.width=6000;page.height=7000;page.margin_left=page.margin_right=500;page.margin_top=page.margin_bottom=500;edit.set_page(page);
        edit.insert({1,0},"Body without header text");for(int i=0;i<30;++i) edit.append_paragraph("Main paragraph with enough text to paginate independently.");
        header=edit.ensure_header(240);text=find_story(edit.state(),header).blocks.front().id;edit.insert({text,0},"HEADER ");
        FrameGeometry size;size.width=640;size.height=480;image=edit.insert_image({text,7},size,2,2,pixels,"Synthetic image","RGBA corner test");
        auto style=find_paragraph(edit.state(),text).style;style.layout.aligned_tabs={{2000,TabAlignment::center},{4000,TabAlignment::right}};edit.set_style(text,style);
    });
    const auto frozen=document->snapshot();TextEditor editor(document);editor.select({{{text,7}},{{text,7}}});editor.erase_forward();
    require(document->snapshot()->objects.empty() && find_paragraph(*document->snapshot(),text).text=="HEADER ","Delete left an image orphan/slot");document->undo();
    require(find_object(*document->snapshot(),image).image==find_object(*frozen,image).image,"Undo did not restore immutable image pixels");
    editor.select({{{text,0}},{{text,0}}});editor.select_all();require(editor.selected_text()==std::string("HEADER ")+std::string(note_reference_character),"Header Ctrl+A escaped its story");
    const auto bytes=typelior::encode_checkpoint(document->checkpoint());auto checkpoint=typelior::decode_checkpoint(bytes);
    require(typelior::encode_checkpoint(checkpoint)==bytes && checkpoint.state->header==header,"Header/image recovery changed authored bytes");
    Snapshot current=checkpoint.state;
    for(int cycle=0;cycle<2;++cycle) {
        current=import_docx(export_docx(current).bytes).checkpoint.state;
        const auto& picture=current->objects.front();
        require(current->header!=body_story && picture.inline_reference && picture.description=="RGBA corner test" && std::equal(picture.image->pixels().begin(),picture.image->pixels().end(),pixels.begin(),pixels.end()),"DOCX changed header/image pixels or metadata");
        const auto p=find_story(*current,current->header).blocks.front().id;
        require(find_paragraph(*current,p).style.layout.aligned_tabs.size()==2,"DOCX lost aligned header tabs");
    }
    const auto layout=layout_document(current,fonts);require(layout.pages.size()>1 && layout.issues.empty(),"Header layout failed or overflowed");
    for(std::size_t page=0;page<layout.pages.size();++page) {
        std::size_t images=0,headers=0;double bottom=0,body=100000;
        for(const auto& line:layout.pages[page].lines) {
            if(line.story==current->header) {++headers;bottom=std::max(bottom,line.top+line.height);}
            else body=std::min(body,line.top);
            images+=line.images.size();
            for(const auto& picture:line.images) {
                const auto hit=hit_test(layout,page,picture.x+picture.width*.25,line.baseline-picture.height*.5);
                require(hit.at.paragraph==line.paragraph,"Image hit escaped its header");
            }
        }
        require(headers==1 && images==1 && body>=bottom,"Repeated header missing, duplicated or overlapping body");
    }
    std::filesystem::create_directories(output);PageRenderer renderer;renderer.write_pdf(layout,output/"headers.pdf");
    const auto raster=renderer.rasterize(layout,0,0,0,600,700,.1);require(!raster.rgb.empty(),"Header raster is empty");
    for(const auto& line:layout.pages.front().lines) for(const auto& picture:line.images) {
        auto sample=[&](double x,double y) {
            const auto px=static_cast<int>((picture.x+picture.width*x)*.1),py=static_cast<int>((line.baseline-picture.height+picture.height*y)*.1);
            const auto at=(std::size_t(py)*raster.width+px)*3;
            return std::array<unsigned char,3>{raster.rgb[at],raster.rgb[at+1],raster.rgb[at+2]};
        };
        const auto red=sample(.25,.25),green=sample(.75,.25),blue=sample(.25,.75),paper=sample(.875,.875);
        require(red[0]>235 && red[1]<20 && red[2]<20 && green[0]<20 && green[1]>235 && green[2]<20 && blue[0]<20 && blue[1]<20 && blue[2]>235,"Image raster channel order or placement changed");
        require(paper[0]>235 && paper[1]>235 && paper[2]>235,"Image transparency did not reveal paper");
    }

    // Real center/right tab fields reserve measured following text, not left stops.
    document->edit("Aligned fields",[&](Edit& edit) {edit.insert({text,7},"\tCENTER\tRIGHT");});
    const auto fields=layout_document(document->snapshot(),fonts);bool centered=false,right=false;
    for(const auto& line:fields.pages.front().lines) if(line.paragraph==text) for(const auto& stop:line.carets) {
        if(stop.byte_offset==8) centered=stop.x<2500 && stop.x>1700;
        if(stop.byte_offset==23) right=std::abs(stop.x-4500)<1;
    }
    require(centered && right,"Aligned tab field geometry is incorrect");
    require(find_paragraph(*frozen,text).text==std::string("HEADER ")+std::string(note_reference_character),"Editing changed a frozen header snapshot");
    // A tall header reduces the footer allocator's available body on every page.
    Document footnote;
    footnote.edit("Header and footnote budget",[](Edit& edit) {
        auto page=edit.state().page;page.width=6000;page.height=5000;page.margin_left=page.margin_right=500;page.margin_top=page.margin_bottom=500;edit.set_page(page);
        edit.insert({1,0},"Body");const auto header=edit.ensure_header(240);const auto p=find_story(edit.state(),header).blocks.front().id;
        edit.insert({p,0},"Tall header");std::vector<std::uint8_t> pixels(16,255);FrameGeometry size;size.width=300;size.height=1000;edit.insert_image({p,11},size,2,2,pixels);
        const auto note=edit.insert_note({1,4},AnchoredKind::footnote);const auto text=find_story(edit.state(),find_object(edit.state(),note).content).blocks.front().id;
        std::string words;for(int i=0;i<180;++i) words+="footnote continuation ";edit.insert({text,0},words);
    });
    const auto joint=layout_document(footnote.snapshot(),fonts);require(joint.pages.size()>1 && joint.issues.empty(),"Header and long footnote did not paginate");
    for(const auto& page:joint.pages) {
        double header_bottom=0;
        for(const auto& line:page.lines) if(line.story==footnote.snapshot()->header) header_bottom=std::max(header_bottom,line.top+line.height);
        for(const auto& line:page.lines) if(line.story!=footnote.snapshot()->header) require(line.top>=header_bottom,"Footnote continuation overlapped repeated header");
    }
    Document tiny;tiny.edit("Small header-free page",[](Edit& edit) {auto page=edit.state().page;page.width=3000;page.height=600;page.margin_left=page.margin_right=page.margin_top=page.margin_bottom=100;edit.set_page(page);});
    require(layout_document(tiny.snapshot(),fonts).pages.size()==1,"Latent header distance rejected a valid short page");

    // Sharing a picture must not duplicate PDF dictionary keys, including on a
    // second export through the same retained renderer/resource cache.
    Document repeated;
    repeated.edit("Repeated picture",[&](Edit& edit) {
        for(int n=0;n<3;++n) {FrameGeometry size;size.width=640;size.height=480;edit.insert_image({1,std::size_t(n)*3},size,2,2,pixels);}
    });
    auto candidate=std::make_shared<DocumentState>(*repeated.snapshot());
    for(auto& object:candidate->objects) object.image=candidate->objects.front().image;
    Document shared({candidate,repeated.checkpoint().next_id});
    const auto pictures=layout_document(shared.snapshot(),fonts);
    require(pictures.pages.size()==1 && pictures.pages[0].lines.front().images.size()==3,"Shared PDF fixture lost placements");
    const std::regex dictionary(R"(/XObject\s*<<([^>]+)>>)"),name(R"(/x[0-9]+)");
    for(int cycle=0;cycle<2;++cycle) {
        const auto path=output/("shared-pictures-"+std::to_string(cycle)+".pdf");renderer.write_pdf(pictures,path);
        std::ifstream file(path,std::ios::binary);const std::string pdf{std::istreambuf_iterator<char>(file),{}};
        std::size_t dictionaries=0;
        for(auto at=std::sregex_iterator(pdf.begin(),pdf.end(),dictionary);at!=std::sregex_iterator();++at) {
            ++dictionaries;std::set<std::string> seen;const auto values=(*at)[1].str();
            for(auto item=std::sregex_iterator(values.begin(),values.end(),name);item!=std::sregex_iterator();++item)
                require(seen.insert(item->str()).second,"Repeated image produced duplicate PDF XObject keys");
        }
        require(dictionaries>0,"Shared PDF resource dictionary was not inspected");
    }

}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Supply pinned font and isolated output");std::ifstream input(argv[1],std::ios::binary);FontFace face(std::vector<std::uint8_t>{std::istreambuf_iterator<char>(input),{}});
        qualify({{"Liberation Serif",false,false,{face}}},argv[2]);std::cout<<"PASS header ownership, image atoms/pixels, Undo, recovery, two DOCX cycles, repeated geometry and aligned tabs\n";
    }catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
