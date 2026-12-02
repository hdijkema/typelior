// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <FL/Fl.H>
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
