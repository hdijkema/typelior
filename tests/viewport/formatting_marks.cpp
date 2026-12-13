// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/paged_view.h>
#include <turjan/render.h>
#include "../ui/native_events.h"
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#ifdef _WIN32
#define NOMINMAX
#include <FL/platform.H>
#endif
using namespace turjan;
using fltk_writer::Fl_Paged_Writer_View;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
bool same(const Anchor& a,const Anchor& b) {
    return a.position.paragraph==b.position.paragraph && a.position.byte_offset==b.position.byte_offset && a.affinity==b.affinity;
}
// Settle the owned native window and current source without touching user input.
void ready(Fl_Paged_Writer_View& view) {
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!view.session()->result() && view.session()->error().empty() && std::chrono::steady_clock::now()<end) Fl::wait(.005);
    require(bool(view.session()->result()),"Formatting marks layout did not finish");
    Fl::check(); view.refresh(); Fl::flush();
}
std::unique_ptr<Fl_RGB_Image> capture(Fl_Window& window) {
    Fl::flush(); window.make_current();
    std::unique_ptr<Fl_RGB_Image> result(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(result && result->d()==3,"Cannot capture formatting marks window");
    return result;
}
// Compare physical pixels in a logical client rectangle, independently of the
// widget's private mark generator. A zero-sized region compares the full image.
std::size_t changed(const Fl_RGB_Image& a,const Fl_RGB_Image& b,int logical_width,double x=0,double y=0,double w=0,double h=0) {
    require(a.data_w()==b.data_w() && a.data_h()==b.data_h(),"Capture dimensions changed");
    const double scale=double(a.data_w())/logical_width;
    const int left=std::max(0,int(std::floor(x*scale))),top=std::max(0,int(std::floor(y*scale)));
    const int right=w>0 ? std::min(a.data_w(),int(std::ceil((x+w)*scale))) : a.data_w();
    const int bottom=h>0 ? std::min(a.data_h(),int(std::ceil((y+h)*scale))) : a.data_h();
    const int as=a.ld() ? a.ld() : a.data_w()*3,bs=b.ld() ? b.ld() : b.data_w()*3;
    std::size_t result=0;
    for(int row=top;row<bottom;++row) for(int col=left;col<right;++col) {
        bool different=false;
        for(int channel=0;channel<3;++channel) different=different || a.data()[0][row*as+col*3+channel]!=b.data()[0][row*bs+col*3+channel];
        result+=different;
    }
    return result;
}
void save(Fl_RGB_Image& image,const std::filesystem::path& path) {
    require(!fl_write_png(path.string().c_str(),&image),"Cannot save formatting marks evidence");
}
}
// Installed consumer: public view API, canonical geometry, actual screen pixels
// and independent normal-render output. No private writer headers are included.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply pinned font and explicit output directory");
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
        const std::filesystem::path output(argv[2]); std::filesystem::create_directories(output);
        auto document=std::make_shared<Document>(); ParagraphId blank=0;
        document->edit("Formatting diagnostic fixture",[&](Edit& edit) {
            edit.set_page({7200,9000,480,480,480,480});
            edit.insert({1,0},"A B\tC\nD"); blank=edit.append_paragraph("");
            edit.append_paragraph("No\xc2\xa0" "break");
            const auto table=edit.insert_table(body_story,3,1,3);
            const auto cells=find_table(edit.state(),table).cells;
            edit.insert({find_story(edit.state(),cells[0]).blocks.front().id,0},"Cell");
            edit.insert({find_story(edit.state(),cells[1]).blocks.front().id,0},"Turned\nText");
            edit.set_cell_text_direction(cells[1],CellTextDirection::clockwise);
            edit.insert_table(cells[2],1,1,1); edit.append_paragraph(cells[2],"");
            edit.append_paragraph("Tail");
        });
        auto session=std::make_shared<LayoutSession>(document,std::vector<FontBinding>{{"Liberation Serif",false,false,{FontFace(bytes)}}});
        typelior_test::NativeEvents events;
        Fl_Double_Window window(660,740,"Synthetic formatting marks");
        auto* view=new Fl_Paged_Writer_View(0,0,660,740,session); view->editable(false); window.end();
        Fl_Double_Window other(400,400); auto* independent=new Fl_Paged_Writer_View(0,0,400,400,session); other.end();
        window.show(); Fl::check();
#ifdef _WIN32
        UpdateWindow(fl_xid(&window));
#endif
        ready(*view);
        require(!view->formatting_marks() && !independent->formatting_marks(),"Formatting marks default is not off");
        const auto snapshot=document->snapshot(); const auto layout=session->result();
        PageRenderer renderer;
        const auto raster=renderer.rasterize(*layout,0,0,0,480,600,96./1440);
        for(const auto zoom:{.75,1.,1.5}) {
            view->zoom(zoom); view->scroll_to(9,12); Fl::flush();
            const auto before=capture(window); const auto cached=view->cached_bytes();
            const auto selected=view->selection(); const auto sx=view->scroll_x(),sy=view->scroll_y();
            view->formatting_marks(true); Fl::flush(); const auto on=capture(window);
            require(changed(*before,*on,window.w())>50,"Formatting marks did not change actual screen pixels");
            require(!independent->formatting_marks(),"View-local marks leaked to another view");
            require(document->snapshot()==snapshot && session->result()==layout && view->layout()==layout,"Formatting marks mutated source/layout");
            require(same(view->selection().first,selected.first) && same(view->selection().last,selected.last) && view->scroll_x()==sx && view->scroll_y()==sy && view->cached_bytes()==cached,"Formatting marks changed selection, scroll or tile cache");
            const auto paper=view->page_rectangle(0);
            const double scale=zoom*96/1440;
            for(const auto& line:layout->pages[0].lines) {
                if(line.paragraph!=1 && line.paragraph!=blank) continue;
                if(line.paragraph==1 && line.first!=0) continue;
                if(line.paragraph==blank) {
                    require(changed(*before,*on,window.w(),paper.x+line.left*scale,paper.y+line.top*scale,220*scale,line.height*scale)>3,
                        "Empty paragraph has no visible paragraph mark");
                } else {
                    for(const auto& cluster:line.clusters) if(cluster.first==1 || cluster.first==3) {
                        const auto point=line_point(line,(cluster.left+cluster.right)/2,line.top+line.height*.55);
                        require(changed(*before,*on,window.w(),paper.x+point.x*scale-3,paper.y+point.y*scale-3,6,6)>0,
                            "Space dot or tab arrow is missing at canonical cluster position");
                    }
                    double end=line.left+line.width;
                    for(const auto& caret:line.carets) if(caret.byte_offset==5) end=caret.x;
                    require(changed(*before,*on,window.w(),paper.x+end*scale,paper.y+line.top*scale,220*scale,line.height*scale)>2,
                        "Consumed LF has no visible manual-line-break marker");
                }
            }
            if(zoom==1.) { save(*before,output/"off.png"); save(*on,output/"on.png"); }
            view->formatting_marks(false); Fl::flush();
            require(changed(*before,*capture(window),window.w())==0,"Turning marks off retained old pixels");
        }
        view->zoom(1); view->scroll_to(0,0); view->formatting_marks(true); Fl::flush();
        renderer.write_pdf(*layout,output/"normal-output.pdf");
        require(renderer.rasterize(*layout,0,0,0,480,600,96./1440).rgb==raster.rgb,"Screen markers changed normal raster output");
        const auto baseline=capture(window);
        document->edit("Whitespace-only edit",[&](Edit& edit) { edit.insert({blank,0},"  "); }); ready(*view);
        const auto partial=capture(window); view->child(0)->redraw(); Fl::flush();
        require(changed(*partial,*capture(window),window.w())==0,"Whitespace mark damage differs from full repaint");
        require(changed(*baseline,*partial,window.w())>0,"Collapsed trailing spaces did not become visible");
        save(*partial,output/"trailing-spaces.png");
        document->undo(); ready(*view);
        const auto restored=capture(window);
        if(changed(*baseline,*restored,window.w())) {
            save(*baseline,output/"undo-before.png");save(*restored,output/"undo-after.png");
            view->child(0)->redraw();Fl::flush();save(*capture(window),output/"undo-full.png");
            view->zoom(1.001);view->zoom(1.);view->scroll_to(0,0);Fl::flush();save(*capture(window),output/"undo-fresh.png");
        }
        require(changed(*baseline,*restored,window.w())==0,"Undo retained stale trailing-space or paragraph marks");
        view->dark_workspace(true); view->formatting_marks(false); Fl::flush(); const auto dark=capture(window);
        view->formatting_marks(true); Fl::flush(); require(changed(*dark,*capture(window),window.w())>50,"Dark workspace lost formatting marks");
        save(*capture(window),output/"dark.png");
        // Selected ink and caret repaints must retain exactly the same marks
        // as a complete redraw, including when a selection is collapsed again.
        view->editable(true); view->focus_editor();
        for(const auto end:{std::size_t(7),std::size_t(0)}) {
            view->select({{{1,0}},{{1,end}}}); Fl::flush();
            const auto selected=capture(window); view->child(0)->redraw(); Fl::flush();
            require(changed(*selected,*capture(window),window.w())==0,"Selection/caret repaint retained stale formatting markers");
        }
        window.hide();
        std::cout<<"PASS formatting marks: source/layout/cache invariance, spaces/tabs/LF/empty paragraphs, zoom, dark and whitespace/Undo damage\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
