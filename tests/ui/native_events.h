// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <FL/Fl.H>
#include <FL/Fl_Widget.H>
#include <stdexcept>

namespace typelior_test {
// Test-process input boundary, not a system keyboard/mouse hook. Native paint,
// focus and sizing still run; explicit synthetic input uses send() or handle().
// Restore the preceding dispatcher when the fixture scope ends.
class NativeEvents {
public:
    NativeEvents() : previous_(Fl::event_dispatch()) {
        if(owner_) throw std::logic_error("Only one synthetic input boundary may be active");
        owner_=this; Fl::event_dispatch(dispatch);
    }
    ~NativeEvents() { Fl::event_dispatch(previous_); owner_=nullptr; }
    NativeEvents(const NativeEvents&)=delete;
    NativeEvents& operator=(const NativeEvents&)=delete;
    // Authorize just the outer dispatch, not native input arriving while that
    // event opens a blocking popup and runs a nested native event loop.
    static int send(int event,Fl_Window* window) {
        if(!owner_) return Fl::handle(event,window);
        auto* boundary=owner_; const bool before=boundary->synthetic_;
        boundary->synthetic_=true;
        try { const int result=Fl::handle(event,window); boundary->synthetic_=before; return result; }
        catch(...) { boundary->synthetic_=before; throw; }
    }
    // Inject a complete non-text key, even when native polling left event_text
    // behind. FLTK's Windows compose() checks that payload before key bindings.
    // Restore every changed global immediately, including exceptional handlers.
    static int key(Fl_Widget& widget,int code,int modifiers=0) {
        const int number=Fl::e_number,keysym=Fl::e_keysym,original=Fl::e_original_keysym;
        const int state=Fl::e_state,length=Fl::e_length,composition=Fl::compose_state;
        auto* text=Fl::e_text;
        char empty[]="";
        auto restore=[&] {
            Fl::e_number=number; Fl::e_keysym=keysym; Fl::e_original_keysym=original;
            Fl::e_state=state; Fl::e_length=length; Fl::e_text=text; Fl::compose_state=composition;
        };
        Fl::e_number=FL_KEYDOWN; Fl::e_keysym=code; Fl::e_original_keysym=code;
        Fl::e_state=modifiers; Fl::e_text=empty; Fl::e_length=0; Fl::compose_state=0;
        try { const int result=widget.handle(FL_KEYDOWN); restore(); return result; }
        catch(...) { restore(); throw; }
    }
    // Complete fixture-owned ASCII text payload; no system input is emitted.
    static int text(Fl_Widget& widget,char value) {
        const int number=Fl::e_number,keysym=Fl::e_keysym,original=Fl::e_original_keysym;
        const int state=Fl::e_state,length=Fl::e_length,composition=Fl::compose_state;
        auto* before=Fl::e_text;char payload[]{value,0};
        auto restore=[&] {Fl::e_number=number;Fl::e_keysym=keysym;Fl::e_original_keysym=original;Fl::e_state=state;Fl::e_length=length;Fl::compose_state=composition;Fl::e_text=before;};
        Fl::e_number=FL_KEYDOWN;Fl::e_keysym=value;Fl::e_original_keysym=value;
        Fl::e_state=0;Fl::e_length=1;Fl::e_text=payload;Fl::compose_state=0;
        try {const int result=widget.handle(FL_KEYDOWN);restore();return result;} catch(...) {restore();throw;}
    }
private:
    inline static NativeEvents* owner_=nullptr;
    Fl_Event_Dispatch previous_;
    bool synthetic_=false;
    static bool input(int event) {
        switch(event) {
        case FL_KEYDOWN: case FL_KEYUP: case FL_SHORTCUT:
        case FL_PUSH: case FL_RELEASE: case FL_DRAG: case FL_MOVE:
        case FL_ENTER: case FL_LEAVE: case FL_MOUSEWHEEL: return true;
        default: return false;
        }
    }
    // FLTK's Windows focus-loss path synthesizes an outside menu click. Ignore
    // it and real desktop input only inside this automated fixture process.
    static int dispatch(int event,Fl_Window* window) {
        auto& boundary=*owner_; const bool synthetic=boundary.synthetic_;
        boundary.synthetic_=false;
        if(input(event) && !synthetic) return 1;
        return boundary.previous_ ? boundary.previous_(event,window) : Fl::handle_(event,window);
    }
};
}
