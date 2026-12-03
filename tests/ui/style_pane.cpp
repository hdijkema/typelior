// SPDX-License-Identifier: LGPL-3.0-or-later
#include "style_pane.h"
#include "presentation.h"
#include "font_catalog.h"
#include "native_events.h"
#include <fltk_dock.h>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Table.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Double_Window.H>
#include <filesystem>
#include <iostream>
#include <stdexcept>
namespace {
void require(bool value,const char* message) { if (!value) throw std::runtime_error(message); }
Fl_Widget* control(Fl_Group& group,std::string_view name) {
    for (int i=0;i<group.children();++i) {
        auto* child=group.child(i);
        if (child->label() && std::string_view(child->label()) == name) return child;
        if (auto* nested=child->as_group()) if (auto* row=control(*nested,name)) return row;
    }
    return nullptr;
}
Fl_Table& list(Fl_Group& group) {
    for(int i=0;i<group.children();++i) if(auto* table=dynamic_cast<Fl_Table*>(group.child(i))) return *table;
    throw std::runtime_error("Styles did not use a native table");
}
// Test-owned event globals drive FLTK's real dispatch/hit testing, not callbacks.
void mouse(Fl_Window& window,int event,int x,int y,int button=FL_LEFT_MOUSE) {
    Fl::e_x=x; Fl::e_y=y; Fl::e_x_root=window.x_root()+x; Fl::e_y_root=window.y_root()+y;
    Fl::e_keysym=FL_Button+button; Fl::e_state=event==FL_PUSH || event==FL_DRAG ? FL_BUTTON1 : 0;
    Fl::e_is_click=event==FL_PUSH; Fl::e_clicks=0;
    typelior_test::NativeEvents::send(event,&window); Fl::flush();
}
// Native captures require visible client pixels. At process-local 200% scale,
// the requested wide/tall fixture can exceed the monitor and return clipped DCs.
void fit_work_area(Fl_Window& window) {
    int x,y,width,height; Fl::screen_work_area(x,y,width,height,window.screen_num());
    const int w=std::min(window.w(),std::max(190,width-32));
    const int h=std::min(window.h(),std::max(180,height-64));
    window.resize(std::clamp(window.x(),x+12,x+std::max(12,width-w-12)),
        std::clamp(window.y(),y+24,y+std::max(24,height-h-40)),w,h);
}
bool equal(const Fl_RGB_Image& a,const Fl_RGB_Image& b) {
    if(a.data_w()!=b.data_w() || a.data_h()!=b.data_h() || a.d()!=b.d()) return false;
    const int bytes=a.data_w()*a.d(),sa=a.ld() ? a.ld() : bytes,sb=b.ld() ? b.ld() : bytes;
    for(int y=0;y<a.data_h();++y) if(!std::equal(a.data()[0]+y*sa,a.data()[0]+y*sa+bytes,b.data()[0]+y*sb)) return false;
    return true;
}
// A local hover/scroll paint must exactly match a forced native full repaint.
void compare(Fl_Window& window,const std::filesystem::path& output) {
    Fl::flush();
    std::unique_ptr<Fl_RGB_Image> partial(fl_capture_window(&window,0,0,window.w(),window.h()));
    window.redraw(); Fl::flush();
    std::unique_ptr<Fl_RGB_Image> full(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(partial && full,"Cannot capture synthetic native window");
    if(!equal(*partial,*full)) {
        fl_write_png((output/"partial.png").string().c_str(),partial.get());
        fl_write_png((output/"full.png").string().c_str(),full.get());
        throw std::runtime_error("Style-list partial repaint differs from full repaint");
    }
}
struct MenuProbe { bool accept=false,seen=false,primed=false; };
void menu_action(void* data) {
    auto& probe=*static_cast<MenuProbe*>(data); auto* menu=Fl::grab(); if(!menu) return;
    // Let native show/enter messages settle before injecting a keyboard decision.
    // Real keyboard events arrive through dispatch, after these queued messages.
    Fl::check();
    const int key=Fl::e_keysym,state=Fl::e_state;
    Fl::e_state=0;
    if(!probe.primed) {
        probe.primed=true;
        // Reproduce FLTK's native focus-loss outside click inside the popup loop.
        // It must not bypass the fixture's input boundary.
        const int x=Fl::e_x_root,y=Fl::e_y_root;
        Fl::e_x_root=100000; Fl::e_y_root=0; Fl::handle(FL_PUSH,menu);
        Fl::e_x_root=x; Fl::e_y_root=y;
        if(probe.accept) { Fl::e_keysym=FL_Down; menu->handle(FL_KEYDOWN); }
        Fl::e_keysym=key; Fl::e_state=state;
        // Let FLTK's menu loop process startup placement and selection before
        // Enter/Escape. A timer callback is not a native keyboard dispatch turn.
        Fl::repeat_timeout(.03,menu_action,data); return;
    }
    probe.seen=true;
    if(probe.accept) { Fl::e_keysym=FL_Down; menu->handle(FL_KEYDOWN); }
    Fl::e_keysym=probe.accept ? FL_Enter : FL_Escape; menu->handle(FL_KEYDOWN);
    Fl::e_keysym=key; Fl::e_state=state;
    Fl::repeat_timeout(.03,menu_action,data);
}
}
// Test-owned native windows/fonts only; no recovery, preferences or clipboard.
int main(int argc,char** argv) {
    try {
        require(argc==3,"Supply explicit artifact directory and process-local scale");
        typelior_test::NativeEvents events;
        const auto output=std::filesystem::path(argv[1]); std::filesystem::create_directories(output);
        Fl::screen_scale(0,std::stoi(argv[2])/100.f);
        typelior::use_system_fonts(false);
        typelior::Presentation text;
        Fl_Double_Window window(820,640,"Styles interaction fixture");
        auto* host=new fltk_dock::Host(12,20,796,600); host->center(*new Fl_Box(0,0,1,1));
        window.end(); window.resizable(host);
        std::vector<std::pair<typelior::StyleCommand,std::string>> commands;
        typelior::StylePane pane(text,[&](auto action,std::string key) { commands.push_back({action,std::move(key)}); });
        auto& panel=host->add_panel("styles","Styles",pane.widget(),fltk_dock::Side::Right,320);
        panel.resize_callback([&] { pane.layout(); });
        std::vector<typelior::StyleEntry> entries;
        for(int i=0;i<36;++i) {
            typelior::StyleEntry entry; entry.definition.key="style-"+std::to_string(i);
            entry.definition.name="Style "+std::to_string(i); entries.push_back(entry);
        }
        pane.refresh(entries,"style-0",false); fit_work_area(window); window.show(); Fl::check();
        auto& table=list(pane.widget());
        const int initial=table.y(),children=table.children();
        for(int i=0;i<20;++i) { pane.refresh(entries,"style-0",false); Fl::flush(); }
        require(table.y()==initial && table.row_position()==0,"Idle refresh moved the native list");
        const auto font_generation=typelior::font_catalog().generation();
        bool dark=false;
        auto exercise=[&] {
            auto& target=*table.window();
            // A synthetic FL_PUSH does not perform Windows' native activation.
            // Raise/focus this test-owned window before exercising its menus.
            fit_work_area(target); target.show(); Fl::focus(nullptr); table.take_focus(); Fl::check();
            for(const auto* name : {"New style...","Clear formatting","Options"}) {
                auto* button=control(pane.widget(),name);
                require(button,"Footer control is absent");
                if(!button->visible()) continue;
                require(button->x()>=pane.widget().x() && button->x()+button->w()<=pane.widget().x()+pane.widget().w() &&
                        button->y()>=table.y()+table.h() && button->y()+button->h()<=pane.widget().y()+pane.widget().h() && button->h()==28,
                        "Resize clipped, stretched or overlapped footer buttons");
            }
            table.row_position(0); Fl::check();
            for(int row : {0,2,4}) {
                const int x=table.x()+12,y=table.y()+row*table.row_height(row)+table.row_height(row)/2;
                if(y+table.row_height(row)/2>table.y()+table.h()) continue;
                const auto before_hover=commands.size();
                mouse(target,FL_MOVE,x,y); compare(target,output);
                require(commands.size()==before_hover,"Hover applied a style");
                const auto before=commands.size(); mouse(target,FL_PUSH,x,y); mouse(target,FL_RELEASE,x,y);
                require(commands.size()==before+1 && commands.back().second=="style-"+std::to_string(row),"A moved cell hit the wrong style");
            }
            for(bool accept : {false,true}) {
                MenuProbe probe{accept}; const auto before=commands.size();
                const int x=table.x()+table.col_width(0)+table.col_width(1)+table.col_width(2)/2;
                const int y=table.y()+table.row_height(0)/2;
                Fl::add_timeout(.05,menu_action,&probe); mouse(target,FL_PUSH,x,y); Fl::remove_timeout(menu_action,&probe);
                mouse(target,FL_RELEASE,x,y);
                if(!probe.seen || commands.size()!=before+(accept ? 1 : 0))
                    throw std::runtime_error("Menu cell decision failed: accept="+std::to_string(accept)+
                        ", seen="+std::to_string(probe.seen)+", command delta="+std::to_string(commands.size()-before));
                if(accept) require(commands.back().second=="style-0","Menu cell used a stale style key");
            }
            table.row_position(12); Fl::check(); compare(target,output);
            const auto position=table.row_position();
            for(int i=0;i<12;++i) { pane.refresh(entries,"style-0",dark); Fl::flush(); }
            require(table.row_position()==position,"Status reset the scroll position");
            mouse(target,FL_MOVE,table.x()+10,table.y()+10); compare(target,output);
            table.row_position(0); Fl::check();
            const auto before_drag=commands.size();
            mouse(target,FL_PUSH,table.x()+10,table.y()+14);
            mouse(target,FL_DRAG,table.x()+10,table.y()+table.h()+12);
            mouse(target,FL_RELEASE,table.x()+10,table.y()+table.h()+12);
            require(commands.size()==before_drag,"Drag cancellation applied a style");
            int first,last,left,right; table.visible_cells(first,last,left,right);
            const int original_top=first;
            mouse(target,FL_MOVE,table.x()+10,table.y()+20);
            const int dy=Fl::e_dy; Fl::e_dy=4; typelior_test::NativeEvents::send(FL_MOUSEWHEEL,&target); Fl::e_dy=dy;
            Fl::flush(); table.visible_cells(first,last,left,right);
            require(first>original_top,"Mouse wheel did not scroll the native table");
            compare(target,output); table.row_position(0); Fl::check();
        };
        exercise();
        for(const auto size : {std::pair{1000,800},std::pair{680,480},std::pair{820,640}}) {
            window.resize(window.x()+9,window.y()+7,size.first,size.second); Fl::check(); exercise();
        }
        host->float_panel(panel,180,180); Fl::check(); exercise();
        auto* floating=panel.window(); floating->resize(210,160,190,180); Fl::check(); exercise();
        floating->resize(210,160,360,560); Fl::check(); exercise();
        pane.previews(true); Fl::check(); exercise();
        dark=true; text.apply(window,true);
        if(table.window()!=&window) text.apply(*table.window(),true);
        pane.refresh(entries,"style-0",true); Fl::check(); compare(*table.window(),output);
        host->dock(panel,fltk_dock::Side::Left); Fl::check(); exercise();
        for(int i=36;i<1000;++i) {
            auto entry=entries.front(); entry.definition.key="style-"+std::to_string(i);
            entry.definition.name="Style "+std::to_string(i); entries.push_back(std::move(entry));
        }
        pane.refresh(entries,"style-0",dark); Fl::check();
        require(table.rows()==1000,"Large style registry was truncated");
        require(table.children()==children,"Styles allocated native widgets per row");
        require(typelior::font_catalog().generation()==font_generation,"Style browsing expanded document font resources");
        std::unique_ptr<Fl_RGB_Image> proof(fl_capture_window(&window,0,0,window.w(),window.h()));
        require(proof && !fl_write_png((output/"styles.png").string().c_str(),proof.get()),"Cannot save style interaction proof");
        panel.resize_callback({}); window.hide();
        std::cout<<"PASS hover/repaint, native cell/menu hits, scroll, resize, move, float/redock and bounded previews at "<<argv[2]<<" percent\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
