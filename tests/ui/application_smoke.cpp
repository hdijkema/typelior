#include "../../src/application.h"
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <fltk_writer/view.h>
#include "../../src/recovery.h"
#include "../../src/presentation.h"
#include "../../src/formatting.h"
#include "../../src/style_dialog.h"
#include "../../src/style_properties.h"
#include "../../src/style_pane.h"
#include <fltk_dock.h>
#include <fltk_utils/window_state.h>
#include <fltk_utils/optional_number.h>
#include <FL/Fl_Preferences.H>
#include <unordered_map>
#include <fltk_colorchooser/color_chooser.h>
#include <cstdlib>
#include <filesystem>
#ifdef TYPELIOR_PAGED_PREVIEW
#include <fltk_writer/paged_view.h>
#include <turjan/render.h>
#include "../../src/fonts.h"
#include "../../src/font_catalog.h"
#endif
#include "../../src/font_chooser.h"
#include <fltk_fontchooser/font_chooser.h>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <array>
#include <charconv>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Double_Window.H>
#include <fltk_toolbar_svg.h>
#include <fltk_css_widgets.h>
#include <fltk_tristate_check_button.h>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Menu_Button.H>
#include <fltk_ribbon/ribbon.h>
#include "../../src/ribbon_icons.h"
#include <FL/Fl_Menu_Bar.H>
#include <FL/fl_ask.H>
#include <FL/fl_utf8.h>
#ifdef TYPELIOR_TEST_CAPTURE
#include "native_events.h"
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#endif
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <sstream>

#if defined(TYPELIOR_TEST_CAPTURE) && defined(TYPELIOR_PAGED_PREVIEW) && defined(_WIN32)
namespace typelior { int system_font_probe(const std::filesystem::path& output); }
#endif

using namespace fltk_writer;

// Test input stays explicit across native popup loops; ordinary builds retain
// FLTK dispatch and do not install the optional test boundary.
static int smoke_event(int event,Fl_Window* window) {
#ifdef TYPELIOR_TEST_CAPTURE
    return typelior_test::NativeEvents::send(event,window);
#else
    return Fl::handle(event,window);
#endif
}

// Find semantic native controls inside tab/group compositions; decorative captions
// and the tab page itself are not editable fields.
static Fl_Widget* font_control(Fl_Group& group,const char* name) {
    for (int i = 0; i < group.children(); ++i) {
        auto* child = group.child(i);
        if (child->tooltip() && std::string_view(child->tooltip()) == name) return child;
        if (!dynamic_cast<Fl_Box*>(child) && !child->as_group() && child->label() && std::string_view(child->label()) == name) return child;
        if (auto* nested = child->as_group()) if (auto* found = font_control(*nested,name)) return found;
    }
    return nullptr;
}
// The smoke path invokes actual UI callbacks, checks their published effects and
// closes automatically. It does not read/write documents or user preferences.
int Application::run_smoke(const char* capture) {
    constexpr bool smoke=true;
#ifdef TYPELIOR_TEST_CAPTURE
    std::optional<typelior_test::NativeEvents> events;
    if(smoke) events.emplace();
#endif
#ifndef TYPELIOR_TEST_CAPTURE
    (void)capture;
#endif
    const char* stage = "initial editing";
    const auto smoke_started=std::chrono::steady_clock::now();
    auto enter_stage = [&](const char* value) {
        stage = value;
        if (smoke) std::cerr << "Smoke: " << stage << " +" << std::chrono::duration<double>(std::chrono::steady_clock::now()-smoke_started).count() << "s\n";
    };
    try {
    window_.show();
    if (start_maximized_) window_.maximize();
    if (smoke) {
        const auto key=Fl::e_keysym;
        Fl::e_keysym=FL_Escape;
        smoke_event(FL_SHORTCUT,&window_);
        Fl::e_keysym=key;
        if (!window_.shown()) throw std::runtime_error("Escape closed the application window");
        const auto initial = document_->snapshot();
        execute(append);
        if (document_->snapshot()->paragraphs.size() != initial->paragraphs.size() + 1)
            throw std::runtime_error("Append command did not commit");
        execute(prefix);
        auto style_at = [&](ParagraphId id, std::size_t at) { return character_style_at(find_paragraph(*document_->snapshot(), id), at); };
#ifdef TYPELIOR_PAGED_PREVIEW
        active_->editor().select({{{1, 0}}, {{1, find_paragraph(*document_->snapshot(), 1).text.size()}}});
        selection();
#endif
        bold_button_->do_callback();
        if (!style_at(1, 0).bold)
            throw std::runtime_error("Bold command did not commit");
        execute(undo);
        if (style_at(1, 0).bold)
            throw std::runtime_error("Undo did not restore formatting");
        execute(redo);
        if (!style_at(1, 0).bold)
            throw std::runtime_error("Redo did not restore formatting");
#ifdef TYPELIOR_PAGED_PREVIEW
        auto wait_layout = [&] {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (!session_->result() && session_->error().empty() && std::chrono::steady_clock::now() < deadline) Fl::wait(.01);
            left_->refresh();
            const auto current = session_->result();
            if (!current || left_->layout() != current)
                throw std::runtime_error("Application current layout did not finish: " + session_->error());
        };
        wait_layout();
        if (!left_->layout() || left_->layout()->pages.size() < 2)
            throw std::runtime_error("Paginated preview did not publish shared current layout: " + session_->error());
        enter_stage("font action history");
        // Exercise real font-group callbacks, retaining the exact original
        // character spans after the corresponding four history reversals.
        left_->select({{{1,0}},{{1,3}}});
        const auto before_effects = find_paragraph(*document_->snapshot(),1).characters;
        const auto effects_revision=document_->snapshot()->revision;
        enter_stage("font underline"); underline_button_->do_callback();
        enter_stage("font strike"); strike_button_->do_callback();
        struct ColorProbe {
            const char* tile;
            bool cancel = false, invoked = false;
            std::string path, error;
            bool dutch = false, text_palette = false;
            static void invoke(void* context) {
                auto& probe = *static_cast<ColorProbe*>(context); auto* popup = Fl::grab();
                if (!popup) { Fl::add_timeout(.01,invoke,context); return; }
                // Settle native popup show/focus messages before the test action,
                // regardless of whether an optional screenshot is requested.
                Fl::check();
                try {
                    fltk_colorchooser::Palette* palette = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* p = dynamic_cast<fltk_colorchooser::Palette*>(popup->child(i))) palette = p;
                    if (!palette) throw std::runtime_error("Missing actual color palette");
                    if(probe.dutch) {
                        bool filter=false,heading=!probe.text_palette;
                        for(int i=0;i<palette->children();++i) if(const auto* label=palette->child(i)->label()) {
                            filter=filter || std::string_view(label)=="Alleen hoog contrast";
                            heading=heading || std::string_view(label)=="Paletkleuren";
                        }
                        if(!filter || !heading) throw std::runtime_error("Dutch color popup labels did not reach actual controls");
                    }
#ifdef TYPELIOR_TEST_CAPTURE
                    if (!probe.path.empty()) {
                        Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                        if (!image || fl_write_png(probe.path.c_str(),image.get())) throw std::runtime_error("Cannot capture color palette");
                    }
#endif
                    probe.invoked = true;
                    if (!probe.cancel) {
                        Fl_Widget* tile = nullptr;
                        for (int i = 0; i < palette->children(); ++i) if (palette->child(i)->tooltip() && std::string_view(palette->child(i)->tooltip()) == probe.tile) tile = palette->child(i);
                        if (!tile) throw std::runtime_error("Color palette lacks requested swatch");
                        tile->do_callback(); return;
                    }
                } catch (const std::exception& error) { probe.error = error.what(); }
                if(probe.dutch && probe.error.empty()) {
                    const int x=Fl::e_x_root,y=Fl::e_y_root;
                    Fl::e_x_root=popup->x_root()+popup->w()+10; Fl::e_y_root=popup->y_root()+10;
                    popup->handle(FL_PUSH); Fl::e_x_root=x; Fl::e_y_root=y;
                    return;
                }
                const int old = Fl::e_keysym; Fl::e_keysym = FL_Escape; popup->handle(FL_KEYDOWN); Fl::e_keysym = old;
            }
        };
        auto choose_color = [&](fltk_colorchooser::Button& picker,const char* tile,const char* suffix,bool cancel = false) {
            ColorProbe probe{tile,cancel}; if (capture) probe.path = std::string(capture)+suffix;
            probe.dutch=presentation_.language()=="nl"; probe.text_palette=&picker==ink_choice_;
            Fl::add_timeout(.01,ColorProbe::invoke,&probe); picker.open(); Fl::remove_timeout(ColorProbe::invoke,&probe);
            if (!probe.invoked || !probe.error.empty()) throw std::runtime_error("Actual color palette failed: "+probe.error);
        };
        enter_stage("font ink"); choose_color(*ink_choice_,"#C00000",".ink-palette.png");
        enter_stage("font highlight"); choose_color(*highlight_choice_,"#FFFF00",".highlight-palette.png"); wait_layout();
        const auto color_snapshot = document_->snapshot();
        theme(true);
        choose_color(*ink_choice_,nullptr,".ink-palette-dark.png",true);
        choose_color(*highlight_choice_,nullptr,".highlight-palette-dark.png",true);
        theme(false);
        if (document_->snapshot() != color_snapshot) throw std::runtime_error("Palette cancel/theme authored a color");
        const auto appearance = active_->editor().character_format();
        if (appearance.underline != TextLine::single || appearance.strike != TextLine::single ||
            appearance.color != std::uint32_t{0xc00000} || appearance.highlight != std::uint32_t{0xffff00})
            throw std::runtime_error("Font-group callbacks did not author the selected appearance");
        enter_stage("font superscript"); super_button_->do_callback(); wait_layout();
        if (active_->editor().character_format().script != ScriptPosition::superscript)
            throw std::runtime_error("Superscript callback did not reach canonical text");
        if(document_->snapshot()->revision!=effects_revision+5)
            throw std::runtime_error("Font-group callbacks committed an unexpected number of edits: "+
                std::to_string(document_->snapshot()->revision-effects_revision));
        enter_stage("font effect undo");
        for (int i = 0; i < 5; ++i) execute(undo);
        wait_layout();
        if (find_paragraph(*document_->snapshot(),1).characters != before_effects)
            throw std::runtime_error("Font-group appearance did not undo exactly");
        enter_stage("direct Font dialog");
        struct FontSettingsProbe { bool accept; bool invoked = false; const char* capture = nullptr; bool dark = false; };
        auto font_settings_action = [](void* context) {
            auto& probe = *static_cast<FontSettingsProbe*>(context); auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Font") return;
            auto* underline = dynamic_cast<Fl_Choice*>(font_control(*modal,"Underline"));
            auto* color = dynamic_cast<fltk_colorchooser::Button*>(font_control(*modal,"Text color"));
            if (!underline || !color || font_control(*modal,"Highlight")) throw std::runtime_error("Font tab color/underline composition is incorrect");
            underline->value(16); underline->do_callback();
            color->selected_color(0x0070c0); color->do_callback();
            auto* line_color = dynamic_cast<fltk_colorchooser::Button*>(font_control(*modal,"Underline color"));
            line_color->selected_color(0xc00000); line_color->do_callback();
            auto* shadow = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,"Shadow"));
            shadow->state(Fl_Tristate_Check_Button::State::on); shadow->do_callback();
            for (auto names : {std::pair{"Strikethrough","Double strikethrough"},std::pair{"Superscript","Subscript"},
                               std::pair{"Emboss","Engrave"},std::pair{"Small caps","All caps"}}) {
                auto* first = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,names.first));
                auto* second = dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,names.second));
                first->state(Fl_Tristate_Check_Button::State::on); first->do_callback();
                second->state(Fl_Tristate_Check_Button::State::on); second->do_callback();
                if (first->state() != Fl_Tristate_Check_Button::State::off) throw std::runtime_error("Font effects failed mutual exclusion");
            }
            auto* scale = dynamic_cast<Fl_Input_Choice*>(font_control(*modal,"Scale (%)"));
            auto* spacing = dynamic_cast<Fl_Choice*>(font_control(*modal,"Character spacing"));
            auto* spacing_by = dynamic_cast<Fl_Input*>(font_control(*modal,"Spacing amount (pt)"));
            auto* position = dynamic_cast<Fl_Choice*>(font_control(*modal,"Text position"));
            auto* position_by = dynamic_cast<Fl_Input*>(font_control(*modal,"Position amount (pt)"));
            auto* kerning = dynamic_cast<Fl_Choice*>(font_control(*modal,"Kerning policy"));
            auto* minimum = dynamic_cast<Fl_Input*>(font_control(*modal,"Kerning minimum (pt)"));
            if (!scale || !spacing || !spacing_by || !position || !position_by || !kerning || !minimum)
                throw std::runtime_error("Advanced Font controls are missing");
            auto* tabs = dynamic_cast<Fl_Tabs*>(scale->parent()->parent());
            if (!tabs) throw std::runtime_error("Advanced Font page is outside its native tabs");
            tabs->value(scale->parent());
            scale->value("95%"); scale->do_callback();
            spacing->value(2); spacing_by->value("0.6"); spacing_by->do_callback();
            position->value(2); position_by->value("2"); position_by->do_callback();
            kerning->value(3); minimum->value("12"); minimum->do_callback();
            bool preview = false;
            for (int i=0;i<scale->parent()->children();++i)
                if (auto* box=dynamic_cast<Fl_Box*>(scale->parent()->child(i)); box && box->image()) preview=true;
            if (!preview || !spacing_by->active() || !position_by->active() || !minimum->active())
                throw std::runtime_error("Advanced Font preview or enabled fields are incorrect");
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                const auto path=std::string(probe.capture)+(probe.dark ? ".font-advanced-dark.png" : ".font-advanced.png");
                if (!image || fl_write_png(path.c_str(),image.get())) throw std::runtime_error("Cannot capture Advanced Font page");
            }
#endif
            auto* action = font_control(*modal,probe.accept ? "OK" : "Cancel");
            probe.invoked = action != nullptr; if (action) action->do_callback();
        };
        const auto before_font_dialog = document_->snapshot();
        FontSettingsProbe cancel_font{false}; Fl::add_timeout(.02,font_settings_action,&cancel_font); font_dialog(); Fl::remove_timeout(font_settings_action,&cancel_font);
        if (!cancel_font.invoked || document_->snapshot() != before_font_dialog) throw std::runtime_error("Font dialog cancel authored changes");
        FontSettingsProbe accept_font{true,false,capture}; Fl::add_timeout(.02,font_settings_action,&accept_font); font_dialog(); Fl::remove_timeout(font_settings_action,&accept_font);
        const auto font_effects = active_->editor().character_format();
        if (!accept_font.invoked || font_effects.color != std::uint32_t{0x0070c0} || font_effects.underline_color != std::uint32_t{0xc00000} ||
            font_effects.underline != TextLine::wave || font_effects.strike != TextLine::double_line || font_effects.script != ScriptPosition::subscript ||
            font_effects.all_caps != true || font_effects.small_caps != false || font_effects.engrave != true || font_effects.emboss != false ||
            font_effects.scale_percent != 95 || font_effects.tracking != 12 || font_effects.baseline_raise != 40 ||
            font_effects.kerning != KerningMode::threshold || font_effects.kerning_minimum != 240)
            throw std::runtime_error("Font dialog did not apply selected character effects");
        execute(undo); wait_layout();
        theme(true);
        const auto before_dark_font=document_->snapshot();
        FontSettingsProbe dark_font{false,false,capture,true}; Fl::add_timeout(.02,font_settings_action,&dark_font); font_dialog(); Fl::remove_timeout(font_settings_action,&dark_font);
        theme(false);
        if (!dark_font.invoked || document_->snapshot()!=before_dark_font)
            throw std::runtime_error("Dark Advanced Font cancel changed document state");
        enter_stage("ribbon geometry");
        const auto ribbon_snapshot = document_->snapshot();
        const int expanded_top = left_->y();
        if (ribbon_->available(*table_page_) || ribbon_->available(*table_design_page_)) throw std::runtime_error("Table context is shown outside a cell");
        execute(toggle_ribbon); execute(focus_ribbon);
        if (!ribbon_->collapsed() || left_->y() >= expanded_top || Fl::focus() != &ribbon_->tabs())
            throw std::runtime_error("Ribbon collapse/focus did not reach the actual workspace");
        execute(toggle_ribbon);
        if (left_->y() != expanded_top || document_->snapshot() != ribbon_snapshot)
            throw std::runtime_error("Ribbon geometry changed document state or failed to expand");
        enter_stage("paragraph formatting");
        const auto second = find_story(*document_->snapshot(), body_story).blocks[1].id;
        enter_stage("center selection");
        left_->select({{{1, 0}}, {{second, 5}}});
        alignment_buttons_[1].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::center ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::center)
            throw std::runtime_error("Center toolbar did not format all selected paragraphs");
        wait_layout();
        const auto& centered = left_->layout()->pages[0].lines[0];
        const auto& page = document_->snapshot()->page;
        const double expected_left = page.margin_left + (page.width - page.margin_left - page.margin_right - centered.width) / 2.;
        if (std::abs(centered.left - expected_left) > .01) throw std::runtime_error("Center command did not reach canonical geometry");
        // Reversed selection ending at paragraph start must exclude that paragraph.
        enter_stage("right selection");
        left_->select({{{second, 0}}, {{1, 0}}});
        alignment_buttons_[2].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::right ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::center)
            throw std::runtime_error("Alignment mishandled reversed paragraph-start boundary");
        enter_stage("alignment undo");
        execute(undo); execute(undo);
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::left ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::left)
            throw std::runtime_error("Multi-paragraph alignment did not undo atomically");
        enter_stage("justified selection");
        wait_layout(); left_->select({{{second, 5}}, {{1, 0}}});
        alignment_buttons_[3].first->do_callback();
        if (find_paragraph(*document_->snapshot(), 1).style.layout.alignment != Alignment::justified ||
            find_paragraph(*document_->snapshot(), second).style.layout.alignment != Alignment::justified)
            throw std::runtime_error("Justify toolbar did not format all selected paragraphs");
        execute(undo); wait_layout(); left_->select({{{1, 0}}, {{1, 0}}});
        enter_stage("shared-window theme");
        const auto geometry = session_->result();
        const auto theme_snapshot = document_->snapshot();
        if (!geometry || geometry->document != theme_snapshot) throw std::runtime_error("Theme check requires current canonical geometry");
        // A view option must not enter history or request another shared layout.
        Fl_Button* marks_button=nullptr;
        for(const auto& [widget,command]:command_buttons_) if(command==toggle_formatting_marks) marks_button=dynamic_cast<Fl_Button*>(widget);
        if(!marks_button) throw std::runtime_error("Missing ribbon paragraph-mark toggle");
        marks_button->do_callback();
        if(!formatting_marks_ || !left_->formatting_marks() || !marks_button->value()) throw std::runtime_error("Ribbon paragraph marks did not turn on");
        const Fl_Menu_Item* marks_item=nullptr;
        for(const auto& [index,id]:menu_ids_) if(id=="Formatting &marks") marks_item=menu_->menu()+index;
        if(!marks_item || !(marks_item->flags&FL_MENU_VALUE) || marks_item->shortcut()!=(FL_CTRL|FL_SHIFT|'8')) throw std::runtime_error("Formatting marks menu/shortcut is inconsistent");
        new_window();
        if(!extra_windows_.back().view->formatting_marks()) throw std::runtime_error("New window did not inherit formatting marks");
        execute(toggle_formatting_marks);
        if(formatting_marks_ || left_->formatting_marks() || extra_windows_.back().view->formatting_marks() || marks_button->value()) throw std::runtime_error("Formatting marks did not turn off in shared windows");
        if(document_->snapshot()!=theme_snapshot || session_->result()!=geometry) throw std::runtime_error("Formatting marks changed the document/shared layout");
        if (extra_windows_.size() != 1 || extra_windows_[0].view->session() != session_)
            throw std::runtime_error("Secondary window did not share the document session");
        extra_windows_[0].view->refresh();
        if (extra_windows_[0].view->layout() != left_->layout()) throw std::runtime_error("Secondary window layout differs");
        theme(true);
        if (left_->selection_color() != fl_rgb_color(38, 79, 120)) throw std::runtime_error("Shared dark CSS selection accent did not reach the writer");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            const auto path = std::string(capture) + ".dark.png";
            if (!image || fl_write_png(path.c_str(), image.get()) != 0) throw std::runtime_error("Cannot capture dark Typelior theme");
        }
#endif
        theme(false);
        if (left_->selection_color() != fl_rgb_color(15, 108, 189)) throw std::runtime_error("Shared Office CSS selection accent did not reach the writer");
        auto* closing_view = extra_windows_[0].view;
        extra_windows_[0].window->do_callback();
        closing_view->do_callback(); // Simulate a queued notification before deferred deletion.
        if (active_ != left_) throw std::runtime_error("Closing window reactivated its deferred editor");
        Fl::check();
        if (!extra_windows_.empty()) throw std::runtime_error("Secondary window ownership was not released");
        if (session_->result() != geometry) {
            const auto current = session_->result();
            throw std::runtime_error("UI theme/layout identity changed: before=" + std::to_string(theme_snapshot->revision) +
                " document=" + std::to_string(document_->snapshot()->revision) +
                " layout=" + (current ? std::to_string(current->document->revision) : std::string("pending"))+" last edit="+document_->undo_label());
        }
        enter_stage("translation and font picker");
        presentation_.translator([](std::string_view id) {
            if (id == "Undo") return std::string("Ongedaan maken");
            if (id == "&Home") return std::string("&Start");
            if (id == "Heading 1") return std::string("Kop 1");
            return std::string(id);
        });
        retranslate();
        bool translated = false;
        for (const auto& [widget, id] : label_ids_)
            if (id == "Undo" && std::string_view(widget->label()) == "Ongedaan maken") translated = true;
        if (!translated) throw std::runtime_error("Runtime host translation did not refresh labels");
        if (std::string(ribbon_->selected()->label()) != "&Start") throw std::runtime_error("Ribbon tab translation did not refresh");
        if (std::string(style_buttons_[1].first->label()) != "Kop 1")
            throw std::runtime_error("Home style dropdown/gallery translation did not refresh");
        presentation_.translator({}); retranslate();
        enter_stage("Dutch dialogs and language boundary");
        const auto untranslated=document_->snapshot();
        const auto untranslated_layout=session_->result();
        const auto untranslated_selection=active_->selection();
        language("nl");
        choose_color(*ink_choice_,nullptr,".nl-ink-palette.png",true);
        choose_color(*highlight_choice_,nullptr,".nl-highlight-palette.png",true);
        if(std::string(ribbon_->selected()->label())!="&Start" || presentation_.tr("Paragraph formatting")!="Alinea" ||
            presentation_.tr("Double strikethrough")!="Dubbel doorhalen" || presentation_.tr("Kerning")!="Afspati\u00ebring" ||
            presentation_.tr("Copy")!="Kopi\u00ebren") throw std::runtime_error("Built-in Dutch UTF-8 catalog did not reach chrome");
        bool menu_translated=false;
        for(const auto& [index,id] : menu_ids_) if(id=="&File" && std::string_view(menu_->text(index))=="&Bestand") menu_translated=true;
        if(!menu_translated) throw std::runtime_error("Dutch menu labels missing");
        for(auto preset : typelior::paragraph_presets) {
            const auto definition=typelior::preset_definition(preset);
            if(presentation_.style_caption(definition.key,definition.name)!=presentation_.tr(definition.name))
                throw std::runtime_error("Built-in caption keys diverged from preset definitions");
        }
        if(presentation_.style_caption("authored-style","Normal")!="Normal" ||
            presentation_.style_caption("preset-0","Copy")!="Copy") throw std::runtime_error("Language translated an authored style name");
        struct DutchProbe { typelior::Presentation* text; const char* capture; const char* name; bool invoked=false; };
        auto dutch_action=[](void* context) {
            auto& probe=*static_cast<DutchProbe*>(context); auto* modal=Fl::modal();
            if(!modal) throw std::runtime_error("Dutch dialog missing");
            Fl_Tabs* pages=nullptr;
            for(int i=0;i<modal->children();++i) if(auto* value=dynamic_cast<Fl_Tabs*>(modal->child(i))) pages=value;
            if(!pages || pages->children()!=2) throw std::runtime_error("Dutch dialog lost its native pages");
            if(modal->w()>560 || modal->h()>555) throw std::runtime_error("Property dialogs are no longer compact");
            for(int page=0;page<2;++page) {
                pages->value(pages->child(page));
                for(int i=0;i<pages->children();++i) if(pages->child(i)->selection_color()!=pages->child(i)->color())
                    throw std::runtime_error("Inactive property tab has selection-accent fill");
#ifdef TYPELIOR_TEST_CAPTURE
                if(probe.capture) {
                    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                    const auto path=std::string(probe.capture)+".nl-"+probe.name+"-"+std::to_string(page)+".png";
                    if(!image || fl_write_png(path.c_str(),image.get())) throw std::runtime_error("Cannot capture Dutch property dialog");
                }
#endif
            }
            auto* cancel=font_control(*modal,probe.text->tr("Cancel").c_str());
            if(!cancel) throw std::runtime_error("Dutch Cancel missing");
            probe.invoked=true; cancel->do_callback();
        };
        for(bool dark : {false,true}) {
            theme(dark);
            DutchProbe font_probe{&presentation_,capture,dark ? "font-dark" : "font"};
            Fl::add_timeout(.02,dutch_action,&font_probe); font_dialog(); Fl::remove_timeout(dutch_action,&font_probe);
            DutchProbe paragraph_probe{&presentation_,capture,dark ? "paragraph-dark" : "paragraph"};
            Fl::add_timeout(.02,dutch_action,&paragraph_probe); paragraph_dialog(); Fl::remove_timeout(dutch_action,&paragraph_probe);
            if(!font_probe.invoked || !paragraph_probe.invoked) throw std::runtime_error("Dutch private Cancel workflow missing");
        }
        try { presentation_.language("xx"); throw std::runtime_error("Unknown language accepted"); }
        catch(const std::invalid_argument&) {}
        if(presentation_.language()!="nl" || presentation_.tr("Unknown message")!="Unknown message")
            throw std::runtime_error("Language fallback changed");
        language("en"); theme(false);
        const auto translated_selection=active_->selection();
        if(document_->snapshot()!=untranslated || session_->result()!=untranslated_layout ||
            translated_selection.first.position.paragraph!=untranslated_selection.first.position.paragraph ||
            translated_selection.first.position.byte_offset!=untranslated_selection.first.position.byte_offset ||
            translated_selection.last.position.paragraph!=untranslated_selection.last.position.paragraph ||
            translated_selection.last.position.byte_offset!=untranslated_selection.last.position.byte_offset)
            throw std::runtime_error("Language or private translated dialogs changed authored state/layout/selection");
        const auto fonts = preview_fonts();
        const auto& actual = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        const auto& expected = fonts[1].faces[0]; // Real bold face, not synthetic bold.
        if (actual.bytes().size() != expected.bytes().size() ||
            !std::equal(actual.bytes().begin(), actual.bytes().end(), expected.bytes().begin()))
            throw std::runtime_error("Bold command did not reach canonical glyph font");
        left_->select({{{1, 0}}, {{second, 5}}});
        if (std::string_view(font_size_->value()) != "11") throw std::runtime_error("Home font size did not resolve the selection");
        struct FontPopupProbe {
            bool accept, invoked = false;
            std::string query, path, error;
            static void invoke(void* context) {
                auto& probe = *static_cast<FontPopupProbe*>(context); auto* popup = Fl::grab();
                if (!popup) { Fl::repeat_timeout(.02,invoke,context); return; }
                try {
                    Fl_Input* query = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* field = dynamic_cast<Fl_Input*>(popup->child(i))) query = field;
                    if (!query) throw std::runtime_error("Font popup has no search field");
                    query->value(probe.query.c_str()); query->do_callback(); Fl::check();
                    // Hover a different visible row without changing the pending
                    // choice; cancel checks below retain snapshot/font identity.
                    Fl_Hold_Browser* list = nullptr;
                    for (int i = 0; i < popup->children(); ++i) if (auto* browser = dynamic_cast<Fl_Hold_Browser*>(popup->child(i))) list = browser;
                    if (list && list->size() > 2) {
                        int row = list->topline()+1; if (row == list->value()) ++row;
                        if (row <= list->size()) {
                            const auto selected = list->value();
                            const int x = list->x()+12, y = list->y()+17+(row-1)*34-list->vposition();
                            const int ox = Fl::e_x, oy = Fl::e_y, rx = Fl::e_x_root, ry = Fl::e_y_root;
                            Fl::e_x = x; Fl::e_y = y; Fl::e_x_root = popup->x_root()+x; Fl::e_y_root = popup->y_root()+y;
                            popup->handle(FL_MOVE); Fl::flush();
                            Fl::e_x = ox; Fl::e_y = oy; Fl::e_x_root = rx; Fl::e_y_root = ry;
                            if (list->value() != selected) throw std::runtime_error("Font hover changed pending choice");
                        }
                    }
#ifdef TYPELIOR_TEST_CAPTURE
                    if (!probe.path.empty()) {
                        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(popup,0,0,popup->w(),popup->h()));
                        if (!image || fl_write_png(probe.path.c_str(),image.get())) throw std::runtime_error("Cannot capture font chooser");
                    }
#endif
                    probe.invoked = true;
                } catch (const std::exception& error) { probe.error = error.what(); }
                const int saved = Fl::e_keysym; Fl::e_keysym = probe.accept && probe.error.empty() ? FL_Enter : FL_Escape;
                popup->handle(FL_KEYDOWN); Fl::e_keysym = saved;
            }
        };
        for (bool dark : {false,true}) {
            theme(dark); const auto before = document_->snapshot(); const auto generation = typelior::font_catalog().generation();
            FontPopupProbe probe{false}; if (capture) probe.path = std::string(capture)+(dark ? ".font-chooser-dark.png" : ".font-chooser.png");
            Fl::add_timeout(.02,FontPopupProbe::invoke,&probe); font_choice_->popup(); Fl::remove_timeout(FontPopupProbe::invoke,&probe);
            if (!probe.invoked || !probe.error.empty() || document_->snapshot() != before || typelior::font_catalog().generation() != generation)
                throw std::runtime_error("Font browsing/cancel changed document resources: "+probe.error);
        }
        theme(false);
        FontPopupProbe choose{true}; choose.query = "liberation sans";
        Fl::add_timeout(.02,FontPopupProbe::invoke,&choose); font_choice_->popup(); Fl::remove_timeout(FontPopupProbe::invoke,&choose); wait_layout();
        if (!choose.invoked || !choose.error.empty() || font_choice_->value() != 1) throw std::runtime_error("Font search did not commit actual Home control: "+choose.error);
        const auto& sans = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        if (style_at(second, 0).family != "Liberation Sans" ||
            sans.bytes().size() != fonts[5].faces[0].bytes().size() || !std::equal(sans.bytes().begin(), sans.bytes().end(), fonts[5].faces[0].bytes().begin()))
            throw std::runtime_error("Home font family did not reach all targets/exact Sans face");
        font_size_->value("14,5"); font_size_->set_changed(); font_size_->input()->do_callback(); wait_layout();
        if (style_at(1, 0).size != 290 || style_at(second, 0).size != 290 || std::string_view(font_size_->value()) != "14.5")
            throw std::runtime_error("Editable Home size did not commit/normalize decimal points");
        execute(undo); execute(undo); wait_layout();
        font_choice_->value(2); font_choice_->do_callback(); italic_button_->do_callback(); wait_layout();
        const auto& mono_bold_italic = left_->layout()->pages[0].lines[0].runs[0].shaped.face;
        if (mono_bold_italic.bytes().size() != fonts[11].faces[0].bytes().size() ||
            !std::equal(mono_bold_italic.bytes().begin(), mono_bold_italic.bytes().end(), fonts[11].faces[0].bytes().begin()))
            throw std::runtime_error("Home italic/font controls did not use the real Mono bold-italic face");
        execute(undo); execute(undo); wait_layout();
        left_->select({{{second, 0}}, {{second, 5}}});
        font_size_->value("18"); font_size_->set_changed(); font_size_->input()->do_callback(); wait_layout();
        left_->select({{{1, 0}}, {{second, 5}}}); selection();
        if (!std::string_view(font_size_->value()).empty()) throw std::runtime_error("Mixed Home font sizes showed a misleading single value");
        execute(undo); wait_layout();
        // The two targets differ in bold. Mixed state must not look uniformly bold.
        if (bold_button_->value() || bold_button_->tooltip() == nullptr || std::string_view(bold_button_->tooltip()).find("Mixed") == std::string_view::npos)
            throw std::runtime_error("Home did not expose mixed bold selection");
        bold_button_->do_callback();
        if (!style_at(1, 0).bold || !style_at(second, 0).bold || style_at(second, 5).bold)
            throw std::runtime_error("Mixed bold did not apply uniformly to touched paragraphs");
        execute(undo); wait_layout();
        const auto before_word = document_->snapshot();
        left_->select({{{1, 0}}, {{1, 3}}}); selection();
        bold_button_->do_callback(); wait_layout();
        left_->select({{{1, 1}}, {{1, 2}}}); selection();
        italic_button_->do_callback(); wait_layout();
        if (style_at(1, 0).bold || !style_at(1, 1).italic || style_at(1, 2).italic || !style_at(1, 3).bold ||
            find_paragraph(*document_->snapshot(), 1).text != find_paragraph(*before_word, 1).text || left_->layout()->pages[0].lines[0].runs.size() < 3)
            throw std::runtime_error("Actual word/letter controls changed neighbors or failed to shape mixed runs");
        execute(undo); execute(undo); wait_layout();
        if (find_paragraph(*document_->snapshot(), 1).characters != find_paragraph(*before_word, 1).characters)
            throw std::runtime_error("Word/letter formatting did not undo exactly");
        left_->select({{{1, 0}}, {{second, 5}}}); selection();
        enter_stage("style gallery");
        // This probe requires the expanded gallery, not its responsive compact
        // group button. List controls add width to the actual paragraph group.
        const auto gallery_window_width=window_.w();
        window_.resize(window_.x(),window_.y(),std::max(1400,gallery_window_width),window_.h());
        ribbon_->layout();Fl::check();
        style_buttons_[1].first->do_callback(); wait_layout();
        if (find_paragraph(*document_->snapshot(), 1).style.name != "Heading 1" ||
            find_paragraph(*document_->snapshot(), second).style.character.size != 400 || !style_buttons_[1].first->value())
            throw std::runtime_error("Home style gallery did not apply a complete named preset");
        execute(undo); wait_layout();
        // Expanded styles reuse all six preview items and the canonical command.
        struct StylePopupProbe { Application* app; bool apply; bool observed = false; const char* capture; bool dark; };
        auto style_popup_action = [](void* context) {
            auto& probe = *static_cast<StylePopupProbe*>(context);
            auto* panel = Fl::modal();
            if (!panel) return;
            probe.observed = probe.app->style_buttons_.size() == 6;
            for (const auto& [item, preset] : probe.app->style_buttons_) probe.observed = probe.observed && panel->contains(item);
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(panel, 0, 0, panel->w(), panel->h()));
                const auto path = std::string(probe.capture) + (probe.dark ? ".styles-popup-dark.png" : ".styles-popup.png");
                if (!image || fl_write_png(path.c_str(), image.get()) != 0) probe.observed = false;
            }
#endif
            const int key = Fl::e_keysym, state = Fl::e_state;
            Fl::e_state = 0;
            if (probe.apply) {
                auto* quote = probe.app->style_buttons_.back().first;
                quote->take_focus(); Fl::e_keysym = FL_Enter; quote->handle(FL_KEYDOWN);
            } else {
                Fl::e_keysym = FL_Escape; smoke_event(FL_SHORTCUT, panel);
            }
            Fl::e_keysym = key; Fl::e_state = state;
        };
        for (bool dark : {false, true}) {
            if (dark) theme(true);
            const auto original = document_->snapshot();
            StylePopupProbe probe{this, false, false, capture, dark};
            Fl::add_timeout(.02, style_popup_action, &probe);
            style_gallery_->expander().do_callback();
            Fl::remove_timeout(style_popup_action, &probe);
            if (!probe.observed || document_->snapshot() != original) throw std::runtime_error("Style grid cancel changed document or lost its items");
            if (dark) theme(false);
        }
        StylePopupProbe style_apply{this, true, false, nullptr, false};
        Fl::add_timeout(.02, style_popup_action, &style_apply);
        style_gallery_->expander().do_callback();
        Fl::remove_timeout(style_popup_action, &style_apply);
        if (!style_apply.observed || find_paragraph(*document_->snapshot(), 1).style.name != "Quote")
            throw std::runtime_error("Expanded style grid did not apply Quote");
        execute(undo); wait_layout();
        left_->select({{{1, 0}}, {{1, 0}}});
        font_size_->value("19"); font_size_->set_changed(); Fl::focus(font_size_->input());
        const auto before_input = document_->snapshot(); status();
        if (std::string_view(font_size_->value()) != "19" || document_->snapshot() != before_input)
            throw std::runtime_error("Status polling replaced uncommitted font input");
        font_size_->clear_changed(); active_->focus_editor(); status();
        enter_stage("paragraph dialog");
        test_style_gallery();
        struct DialogProbe { bool cancel; bool triggered = false; Fl_Timeout_Handler retry = nullptr; const char* capture = nullptr; bool dark = false; int spacing_mode = 5; bool signed_indent=false; };
        auto dialog_action = [](void* context) {
            auto& probe = *static_cast<DialogProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Paragraph formatting") {
                Fl::add_timeout(.01,probe.retry,context); return;
            }
            const char* labels[]{"Before (pt)","After (pt)","Left (cm)","Right (cm)","First line (cm)"};
            const char* entered[]{"12","6",probe.signed_indent ? "-0.3175" : "0.3175",probe.signed_indent ? "-0.635" : "0","0.3175"};
            for(int i=0;i<5;++i) {
                auto* input=dynamic_cast<fltk_utils::OptionalNumber*>(font_control(*modal,labels[i]));
                if(!input) throw std::runtime_error("Shared Paragraph field is missing");
                input->input().value(entered[i]);
            }
            for(const auto* label : {"Widow and orphan control","Keep with next","Keep lines together"}) {
                auto* option=dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,label));
                if(!option) throw std::runtime_error("Paragraph pagination control is missing");
                option->state(Fl_Tristate_Check_Button::State::on); option->do_callback();
            }
            auto* special=dynamic_cast<Fl_Choice*>(font_control(*modal,"First line mode"));
            special->value(3); special->do_callback();
            auto* line_mode=dynamic_cast<Fl_Choice*>(font_control(*modal,"Line spacing"));
            auto* line_amount=dynamic_cast<fltk_utils::OptionalNumber*>(font_control(*modal,"Line spacing amount"));
            if(probe.spacing_mode==6) {
                line_mode->value(3); line_mode->do_callback();
                line_mode->value(6); line_mode->do_callback();
                if(line_amount->value()!=2.) throw std::runtime_error("Switching Double to Multiple lost its effective amount");
            }
            line_mode->value(probe.spacing_mode); line_mode->do_callback();
            line_amount->input().value(probe.spacing_mode==6 ? "1,25" : probe.spacing_mode==4 ? "18" : "14,5"); line_amount->do_callback();
            auto* contextual=dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,"No space between paragraphs of the same style"));
            if(!contextual) throw std::runtime_error("Contextual spacing field is missing");
            contextual->state(probe.signed_indent ? Fl_Tristate_Check_Button::State::off : Fl_Tristate_Check_Button::State::on); contextual->do_callback();
            auto* page_break=dynamic_cast<Fl_Tristate_Check_Button*>(font_control(*modal,"Page break before"));
            auto* pages=dynamic_cast<Fl_Tabs*>(page_break->parent()->parent());
            pages->value(page_break->parent());
            page_break->state(Fl_Tristate_Check_Button::State::on); page_break->do_callback();
            pages->value(special->parent());
            // A nested Tabs OK stays private until the containing Paragraph OK.
            struct TabProbe { bool invoked=false; } tabs;
            auto tab_action=[](void* context) {
                auto& tabs=*static_cast<TabProbe*>(context); auto* child=Fl::modal();
                if(!child || !child->label() || std::string_view(child->label())!="Tabs") return;
                auto* keep=dynamic_cast<Fl_Check_Button*>(font_control(*child,"Keep existing tab stops"));
                keep->value(0); keep->do_callback(); font_control(*child,"Clear all")->do_callback();
                auto* position=dynamic_cast<Fl_Input*>(font_control(*child,"Position (pt)"));
                for(auto* value : {"36","72"}) { position->value(value); font_control(*child,"Set")->do_callback(); }
                tabs.invoked=true; font_control(*child,"OK")->do_callback();
            };
            Fl::add_timeout(.01,tab_action,&tabs); font_control(*modal,"Tabs...")->do_callback(); Fl::remove_timeout(tab_action,&tabs);
            if(!tabs.invoked) throw std::runtime_error("Paragraph did not compose the native Tabs editor");
#ifdef TYPELIOR_TEST_CAPTURE
            if(probe.capture) {
                Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                const auto path=std::string(probe.capture)+(probe.dark ? ".paragraph-dark.png" : ".paragraph.png");
                if(!image || fl_write_png(path.c_str(),image.get())) throw std::runtime_error("Cannot capture shared Paragraph editor");
                pages->value(page_break->parent()); Fl::check();
                image.reset(fl_capture_window(modal,0,0,modal->w(),modal->h()));
                const auto flow_path=std::string(probe.capture)+(probe.dark ? ".paragraph-flow-dark.png" : ".paragraph-flow.png");
                if(!image || fl_write_png(flow_path.c_str(),image.get())) throw std::runtime_error("Cannot capture Paragraph text flow");
                pages->value(special->parent());
            }
#endif
            auto* action=font_control(*modal,probe.cancel ? "Cancel" : "OK");
            if(action) { probe.triggered=true; action->do_callback(); }
        };
        for (int mode : {0,1,2,3,4,5,6,7,8}) {
            const bool cancel=mode==0 || mode==2; theme(mode==2);
            const auto original = document_->snapshot();
            const int spacing_mode=mode==3 ? 6 : mode==4 ? 4 : mode==5 ? 1 : mode==6 ? 2 : mode==7 ? 3 : 5;
            const auto expected_spacing=spacing_mode==6 ? LineSpacing{LineSpacingRule::multiple,300} :
                spacing_mode==4 ? LineSpacing{LineSpacingRule::at_least,360} : spacing_mode<=3 ?
                LineSpacing{LineSpacingRule::multiple,spacing_mode==1 ? 240 : spacing_mode==2 ? 360 : 480} : LineSpacing{LineSpacingRule::exact,290};
            DialogProbe probe{cancel,false,dialog_action,mode<=2 ? capture : nullptr,mode==2,spacing_mode,mode==8}; Fl::add_timeout(.01, dialog_action, &probe);
            paragraph_dialog(); Fl::remove_timeout(dialog_action, &probe);
            if (!probe.triggered) throw std::runtime_error("Actual paragraph dialog was not exercised");
            if (cancel && document_->snapshot() != original) throw std::runtime_error("Paragraph dialog cancel authored changes");
            if (!cancel) {
                const auto& applied = find_paragraph(*document_->snapshot(), 1).style.layout;
                if (applied.space_before != 240 || applied.space_after != 120 || applied.left_indent != (mode==8 ? -180 : 180) || applied.right_indent != (mode==8 ? -360 : 0) || applied.first_line_indent != -180 ||
                    applied.contextual_spacing!=(mode!=8) || !applied.page_break_before || !applied.keep_with_next || !applied.keep_lines || !applied.widow_control || applied.tabs!=std::vector<Twips>{720,1440} || applied.line_spacing!=expected_spacing)
                    throw std::runtime_error("Paragraph dialog did not apply authored point values");
                execute(undo); wait_layout();
            }
        }
        theme(false);
        // Real manager controls: private cancel, create/apply, rename and reversible deletion.
        enter_stage("style manager");
        struct StyleManagerProbe { int mode; bool invoked = false; const char* capture; bool dark = false; };
        auto manager_action = [](void* context) {
            auto& probe = *static_cast<StyleManagerProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal || !modal->label() || std::string_view(modal->label()) != "Modify style") return;
            auto control = [&](const char* label) -> Fl_Widget* {
                for (int i = 0; i < modal->children(); ++i) if ((modal->child(i)->label() && std::string_view(modal->child(i)->label()) == label) || (modal->child(i)->tooltip() && std::string_view(modal->child(i)->tooltip()) == label)) return modal->child(i);
                return nullptr;
            };
            if (probe.mode <= 1) control("New")->do_callback();
            if (probe.mode != 3) {
                dynamic_cast<Fl_Input*>(control("Name"))->value(probe.mode == 2 ? "Renamed managed" : "Smoke managed");
                auto* format = dynamic_cast<Fl_Menu_Button*>(control("Format"));
                struct ChildProbe { int page, mode; bool cancel, verify_empty, invoked = false; const char* capture; bool dark; };
                auto child_action = [](void* context) {
                    auto& child = *static_cast<ChildProbe*>(context);
                    auto* modal = Fl::modal();
                    const char* titles[]{"Style font", "Style paragraph", "Style tabs"};
                    if (!modal || !modal->label() || std::string_view(modal->label()) != titles[child.page]) { if (modal) modal->do_callback(); return; }
                    auto field = [&](const char* label) { return font_control(*modal,label); };
                    child.invoked = true;
                    if (child.page == 0) {
                        auto* font = dynamic_cast<Fl_Font_Chooser*>(field("Font family"));
                        if (!font || !font->expanded()) throw std::runtime_error("Font dialog has no expanded family list");
                        auto* size = dynamic_cast<Fl_Input*>(field("Size (pt)"));
                        auto* faces = dynamic_cast<Fl_Hold_Browser*>(field("Font style"));
                        auto* sizes = dynamic_cast<Fl_Hold_Browser*>(field("Point sizes"));
                        if (!size || !faces || !sizes || sizes->size() != 14) throw std::runtime_error("Font dialog native lists are missing");
                        if (child.verify_empty && (font->value() != 0 || std::string_view(size->value()) != "" || faces->value() != 0)) child.invoked = false;
                        sizes->value(8); sizes->do_callback();
                        if (std::string_view(size->value()) != "18") throw std::runtime_error("Point list did not update its editable field");
                        font->value(2); size->value(child.cancel ? "31" : child.mode == 2 ? "19" : "18,0");
                        faces->value(3); faces->do_callback(); size->do_callback();
                    } else if (child.page == 1) {
                        auto* before=dynamic_cast<fltk_utils::OptionalNumber*>(field("Before (pt)"));
                        auto* after=dynamic_cast<fltk_utils::OptionalNumber*>(field("After (pt)"));
                        auto* line_mode=dynamic_cast<Fl_Choice*>(field("Line spacing"));
                        if(child.verify_empty && (before->value() || after->value() || line_mode->value()!=0))
                            throw std::runtime_error("Cancelled child Paragraph changed its parent draft");
                        dynamic_cast<Fl_Choice*>(field("Alignment"))->value(2);
                        before->value(12); after->value(6);
                        line_mode->value(3); line_mode->do_callback();
                        dynamic_cast<Fl_Tristate_Check_Button*>(field("Page break before"))->state(Fl_Tristate_Check_Button::State::mixed);
                    } else {
                        auto* inherit = dynamic_cast<Fl_Check_Button*>(field("Use tabs from base style")); inherit->value(0); inherit->do_callback();
                        field("Clear all")->do_callback();
                        auto* position = dynamic_cast<Fl_Input*>(field("Position (pt)")); position->value("36"); field("Set")->do_callback();
                        position->value("72"); field("Set")->do_callback();
                        Fl_Hold_Browser* list = nullptr;
                        for (int i = 0; i < modal->children(); ++i) if (auto* browser = dynamic_cast<Fl_Hold_Browser*>(modal->child(i))) list = browser;
                        if (!list || list->size() != 2) child.invoked = false;
                        else { list->value(2); field("Delete")->do_callback(); if (list->size() != 1) child.invoked = false; }
                        position->value("72"); field("Set")->do_callback();
                    }
#ifdef TYPELIOR_TEST_CAPTURE
                    if (child.capture && !child.cancel) {
                        Fl::check();
                        std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                        const char* suffix[]{".style-font", ".style-paragraph", ".style-tabs"};
                        const auto path = std::string(child.capture) + suffix[child.page] + (child.dark ? "-dark.png" : ".png");
                        if (!image || fl_write_png(path.c_str(), image.get()) != 0) child.invoked = false;
                    }
#endif
                    field(child.cancel ? "Cancel" : "OK")->do_callback();
                };
                auto open = [&](int page, bool cancel, bool verify) {
                    ChildProbe child{page, probe.mode, cancel, verify, false, probe.mode == 0 ? probe.capture : nullptr, probe.dark};
                    Fl::add_timeout(.02, child_action, &child); format->menu()[page].do_callback(format); Fl::remove_timeout(child_action, &child);
                    return child.invoked;
                };
                if (probe.mode <= 1 && !open(0, true, false)) { modal->do_callback(); return; }
                if (!open(0, false, probe.mode <= 1)) { modal->do_callback(); return; }
                if (probe.mode <= 1 && (!open(1,true,false) || !open(1,false,true) || !open(2,false,false))) { modal->do_callback(); return; }
                auto* direct_size = dynamic_cast<Fl_Input_Choice*>(control("Size (pt)"));
                if (!direct_size || !direct_size->menu() || !direct_size->menu()[0].text) throw std::runtime_error("Style size has no native dropdown");
                direct_size->value(probe.mode == 2 ? "20" : "18"); direct_size->do_callback();

            }
#ifdef TYPELIOR_TEST_CAPTURE
            if (probe.capture && probe.mode == 0) {
                Fl::check();
                std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                const auto path = std::string(probe.capture) + (probe.dark ? ".style-manager-dark.png" : ".style-manager.png");
                if (!image || fl_write_png(path.c_str(), image.get()) != 0) { modal->do_callback(); return; }
            }
#endif
            auto* action = control(probe.mode == 0 ? "Cancel" : probe.mode == 1 ? "OK" : probe.mode == 2 ? "OK" : "Delete");
            probe.invoked = action != nullptr;
            if (action) action->do_callback(); else modal->do_callback();
        };
        for (bool dark : {false, true}) {
            theme(dark); const auto before = document_->snapshot();
            StyleManagerProbe probe{0, false, capture, dark};
            Fl::add_timeout(.02, manager_action, &probe); manage_styles(); Fl::remove_timeout(manager_action, &probe);
            if (!probe.invoked || document_->snapshot() != before) throw std::runtime_error("Style manager cancel authored a definition");
        }
        theme(false);
        const auto before_manager = document_->snapshot();
        auto run_manager = [&](int mode) {
            StyleManagerProbe probe{mode, false, nullptr}; Fl::add_timeout(.02, manager_action, &probe);
            manage_styles(); Fl::remove_timeout(manager_action, &probe);
            if (!probe.invoked) throw std::runtime_error("Style manager action did not run");
            wait_layout();
        };
        run_manager(1);
        const auto managed = find_paragraph(*document_->snapshot(), 1).style_definition;
        if (!managed || find_named_style(*document_->snapshot(), managed).name != "Smoke managed" || style_at(1, 0).size != 360)
            throw std::runtime_error("Style manager did not create/apply an actual definition");
        run_manager(2);
        const auto& managed_definition = find_named_style(*document_->snapshot(), managed);
        if (find_paragraph(*document_->snapshot(), 1).style.name != "Renamed managed" || style_at(1, 0).size != 400 ||
            managed_definition.character.bold != true || managed_definition.character.italic != false ||
            managed_definition.layout.tabs != std::optional<std::vector<Twips>>{{720, 1440}} ||
            managed_definition.layout.line_spacing != std::optional<LineSpacing>{{LineSpacingRule::multiple,480}} ||
            find_paragraph(*document_->snapshot(), 1).style.layout.space_before != 240)
            throw std::runtime_error("Style subdialogs lost inheritance or another property group");
        execute(undo); wait_layout();
        run_manager(3);
        if (find_paragraph(*document_->snapshot(), 1).style_definition || style_at(1, 0).size != 360)
            throw std::runtime_error("Style deletion changed resolved appearance");
        execute(undo); execute(undo); wait_layout();
        if (document_->snapshot()->styles != before_manager->styles || find_paragraph(*document_->snapshot(), 1).style != find_paragraph(*before_manager, 1).style)
            throw std::runtime_error("Style manager operations did not undo exactly");
        // The compact group must expose the same real controls and document path.
        enter_stage("compact Font panel");
        auto* font_group = dynamic_cast<fltk_ribbon::Group*>(font_choice_->parent()->parent()->parent());
        auto* home = ribbon_->selected();
        window_.resize(window_.x(), window_.y(), 600, 800); ribbon_->layout(); Fl::check();
        if (!font_group || !home->compact(*font_group)) throw std::runtime_error("Small Home did not compact Font");
        struct FontPanelProbe { Application* app; bool invoked = false; const char* capture; };
        FontPanelProbe font_probe{this, false, capture};
        auto panel_action = [](void* context) {
            auto& probe = *static_cast<FontPanelProbe*>(context);
            auto* modal = Fl::modal();
            if (!modal) return;
            if (modal->contains(probe.app->font_choice_)) {
                probe.app->font_choice_->value(1);
                probe.app->font_choice_->do_callback();
                probe.invoked = true;
#ifdef TYPELIOR_TEST_CAPTURE
                if (probe.capture) {
                    Fl::check();
                    std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(modal, 0, 0, modal->w(), modal->h()));
                    if (!image || fl_write_png((std::string(probe.capture) + ".font-panel.png").c_str(), image.get()) != 0)
                        probe.invoked = false;
                }
#endif
            }
            modal->do_callback();
        };
        Fl::add_timeout(.02, panel_action, &font_probe);
        home->open(*font_group);
        Fl::remove_timeout(panel_action, &font_probe);
        if (!font_probe.invoked || active_->editor().character_format().family != "Liberation Sans")
            throw std::runtime_error("Compact Font panel did not set view-local typing attributes");
        active_->insert_text("probe"); wait_layout();
        if (style_at(1, 0).family != "Liberation Sans") throw std::runtime_error("Typed font did not reach canonical character spans");
        execute(undo); wait_layout();
        window_.resize(window_.x(), window_.y(), 1100, 800); ribbon_->layout(); Fl::check();
        if (home->compact(*font_group) || !font_choice_->visible_r()) throw std::runtime_error("Wide Home did not restore Font");
        execute(indent_more);
        if (find_paragraph(*document_->snapshot(), 1).style.layout.left_indent != 180) throw std::runtime_error("Home indent did not apply");
        execute(undo); wait_layout();
        enter_stage("table insertion controls"); test_table_insertion(capture);
        enter_stage("table editing");
        const auto end = find_paragraph(*document_->snapshot(), 1).text.size();
        left_->select({{{1, end}}, {{1, end}}}); insert_table(2, 2);
        const auto table_id = document_->snapshot()->tables.back().id;
        const auto cell_stories = find_table(*document_->snapshot(), table_id).cells;
        for (const auto* text : {"Name", "Value", "Alpha", "123"}) {
            active_->insert_text(text);
            if (std::string_view(text) != "123") active_->editor().move_cell(1);
        }
        execute(align_center); wait_layout();
        if (left_->layout()->pages[0].cells.size() != 4 ||
            paragraph_story(*document_->snapshot(), active_->selected_paragraph()) != cell_stories.back())
            throw std::runtime_error("App table insertion/cell editing did not reach canonical geometry");
        test_table_resizing(capture); wait_layout();
        test_table_selection(capture); wait_layout();
        if (!ribbon_->available(*table_page_) || !ribbon_->available(*table_design_page_)) throw std::runtime_error("Cell selection did not expose table tools");
        auto* home_page = ribbon_->selected();
        ribbon_->select(*table_page_);
        const auto original_cell = active_->selected_paragraph();
        for (const auto command : {row_above, row_below, column_left, column_right}) {
            for (const auto& [widget, action] : command_buttons_) if (action == command) widget->do_callback();
            const auto grown = find_table(*document_->snapshot(), table_id);
            const bool row = command == row_above || command == row_below;
            if (grown.rows != (row ? 3u : 2u) || grown.columns != (row ? 2u : 3u))
                throw std::runtime_error("Ribbon row/column command did not grow the table");
            active_->insert_text("new cell"); execute(undo); execute(undo); wait_layout();
            if (active_->selected_paragraph() != original_cell || left_->layout()->pages[0].cells.size() != 4)
                throw std::runtime_error("Ribbon row/column undo lost original caret or geometry");
        }
        for (const auto command : {row_remove, column_remove}) {
            table_delete_menu_->value(command==row_remove ? 0 : 1);
            table_delete_menu_->menu()[table_delete_menu_->value()].do_callback(table_delete_menu_);
            wait_layout();
            const auto reduced = find_table(*document_->snapshot(), table_id);
            if (reduced.rows != (command == row_remove ? 1u : 2u) || reduced.columns != (command == row_remove ? 2u : 1u) ||
                left_->layout()->pages[0].cells.size() != 2)
                throw std::runtime_error("Ribbon deletion did not remove the current table band/geometry");
            execute(undo); wait_layout();
            if (active_->selected_paragraph() != original_cell || left_->layout()->pages[0].cells.size() != 4)
                throw std::runtime_error("Table band Undo lost original caret/geometry");
        }
        const auto editable_state = document_->snapshot();
        active_->editable(false);
        bool read_only_rejected=false;
        try { active_->remove_table_row(); } catch(const std::logic_error&) { read_only_rejected=true; }
        active_->editable(true);
        if (!read_only_rejected || document_->snapshot()!=editable_state) throw std::runtime_error("Read-only view accepted row deletion");
        enter_stage("nested table editing");
        insert_table(1, 2); active_->insert_text("Inner table"); wait_layout();
        if (document_->snapshot()->tables.size() != 2 || left_->layout()->pages[0].cells.size() != 6)
            throw std::runtime_error("App nested table did not reach canonical geometry");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".nested.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture nested table workspace");
        }
#endif
        execute(table_remove);
        if (document_->snapshot()->tables.size() != 1) throw std::runtime_error("Nested deletion removed the outer table");
        execute(undo); execute(undo); execute(undo); wait_layout();
        if (document_->snapshot()->tables.size() != 1 || active_->selected_paragraph() != original_cell)
            throw std::runtime_error("Nested table history escaped the parent cell");
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".table-tools.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture contextual table tools");
            // Inspect the same authored controls in localized light/dark and
            // compact layouts; themes and window sizes are restored afterwards.
            const auto prior_language=std::string(presentation_.language());
            const int prior_width=window_.w(),prior_height=window_.h();
            language("nl");
            for(bool dark:{false,true}) {
                theme(dark); Fl::check(); window_.redraw(); Fl::flush();
                std::unique_ptr<Fl_RGB_Image> localized(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
                const auto path=std::string(capture)+(dark ? ".table-tools-nl-dark.png" : ".table-tools-nl.png");
                if(!localized || fl_write_png(path.c_str(),localized.get())) throw std::runtime_error("Cannot capture localized table ribbon");
            }
            theme(false); window_.size(600,500); Fl::check(); window_.redraw(); Fl::flush();
            std::unique_ptr<Fl_RGB_Image> compact(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
            if(!compact || fl_write_png((std::string(capture)+".table-tools-narrow.png").c_str(),compact.get())) throw std::runtime_error("Cannot capture compact table ribbon");
            window_.size(prior_width,prior_height); language(prior_language); Fl::check();
        }
#endif
        table_delete_menu_->value(2); table_delete_menu_->menu()[2].do_callback(table_delete_menu_);
        wait_layout();
        if (!document_->snapshot()->tables.empty()) throw std::runtime_error("App table removal did not commit");
        if (ribbon_->available(*table_page_) || ribbon_->available(*table_design_page_) || ribbon_->selected() == table_page_ || ribbon_->selected()==table_design_page_) throw std::runtime_error("Table deletion left a stale context tab");
        execute(undo);
        const auto undo_caret = active_->selected_paragraph();
        wait_layout();
        if (document_->snapshot()->tables.empty() || find_paragraph(*document_->snapshot(), active_->selected_paragraph()).text != "123")
            throw std::runtime_error("App table undo lost cell text/caret: " + std::to_string(active_->selected_paragraph()) +
                " immediate=" + std::to_string(undo_caret) + " text=" + find_paragraph(*document_->snapshot(), active_->selected_paragraph()).text);
        ribbon_->select(*home_page);
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            window_.size(600, 500); Fl::check();
            home_page->reveal(*alignment_buttons_.back().first); Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png((std::string(capture) + ".narrow.png").c_str(), image.get()) != 0)
                throw std::runtime_error("Cannot capture narrow ribbon workspace");
            window_.size(1100, 800); Fl::check();
            // Exercise actual Home callbacks for a readable synthetic style sample.
            left_->select({{{1, 0}}, {{1, 0}}}); style_buttons_[2].first->do_callback(); wait_layout();
            left_->select({{{second, 0}}, {{second, 0}}}); style_buttons_[1].first->do_callback(); wait_layout();
            const auto sample = find_story(*document_->snapshot(), body_story).blocks[4].id;
            left_->select({{{sample, 0}}, {{sample, find_paragraph(*document_->snapshot(), sample).text.size()}}}); font_choice_->value(2); font_choice_->do_callback();
            font_size_->value("11.5"); font_size_->set_changed(); font_size_->input()->do_callback();
            wait_layout();
            const auto sample_state = document_->snapshot();
            for (const auto& p : sample_state->paragraphs) if (p->text.starts_with("Unicode:")) {
                const auto first = p->text.find("caf\xC3\xA9");
                if (first == std::string::npos) break;
                left_->select({{{p->id, first}}, {{p->id, first + 5}}});
                font_choice_->value(1); font_choice_->do_callback();
                bold_button_->do_callback(); italic_button_->do_callback(); wait_layout(); Fl::check();
                std::unique_ptr<Fl_RGB_Image> selected(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
                if (!selected || fl_write_png((std::string(capture) + ".characters.png").c_str(), selected.get()) != 0)
                    throw std::runtime_error("Cannot capture selected-word formatting");
                break;
            }
            left_->select({{{1, 0}}, {{1, 0}}}); selection();
            if (font_choice_->value() != 1 || std::string_view(font_size_->value()) != "28" || !style_buttons_[2].first->value())
                throw std::runtime_error("Home state differs from the captured title caret");
            turjan::PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".pdf");
            theme(true); Fl::check();
            std::unique_ptr<Fl_RGB_Image> dark_image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!dark_image || fl_write_png((std::string(capture) + ".styled-dark.png").c_str(), dark_image.get()) != 0)
                throw std::runtime_error("Cannot capture styled dark Home workspace");
            theme(false); Fl::check();
        }
#endif
#endif
#ifdef TYPELIOR_TEST_CAPTURE
        if (capture) {
            Fl::check();
            std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_, 0, 0, window_.w(), window_.h()));
            if (!image || fl_write_png(capture, image.get()) != 0)
                throw std::runtime_error("Cannot capture Typelior preview");
        }
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
        if (typelior::font_families().size() > 3) {
            const auto& families = typelior::font_families();
            auto chosen = std::find(families.begin(), families.end(), "Arial");
            if (chosen == families.end()) throw std::runtime_error("OS font UI probe requires Arial");
            active_ = left_; active_->editor().select({{{1,0}},{{1,find_paragraph(*document_->snapshot(),1).text.size()}}});
            typelior::ParagraphFormatPatch normal; normal.bold = false; normal.italic = false; formatting(normal);
            font_choice_->value(static_cast<int>(chosen - families.begin())); font_choice_->do_callback(); wait_layout();
            const auto& run = left_->layout()->pages[0].lines.front().runs.front();
            bool matched = false;
            for (const auto& binding : typelior::font_catalog().bindings()) if (binding.family == "Arial" && !binding.bold && !binding.italic)
                matched = run.shaped.face.bytes().data() == binding.faces.front().bytes().data();
            if (!matched || style_at(1,0).family != "Arial") throw std::runtime_error("OS font choice did not reach actual document glyphs");
#ifdef TYPELIOR_TEST_CAPTURE
            if (capture) {
                Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
                if (!image || fl_write_png((std::string(capture) + ".system-font.png").c_str(), image.get())) throw std::runtime_error("Cannot capture OS font UI");
                PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".system-font.pdf");
            }
#endif
            const auto century = std::find(families.begin(), families.end(), "Century");
            if (century != families.end()) {
                // Reproduce switching family while Bold is already active.
                bold_button_->do_callback();
                font_choice_->value(static_cast<int>(century - families.begin())); font_choice_->do_callback();
                italic_button_->do_callback(); wait_layout();
                const auto& face = left_->layout()->pages[0].lines.front().runs.front().shaped.face;
                if (style_at(1,0).family != "Century" || !style_at(1,0).bold || !style_at(1,0).italic)
                    throw std::runtime_error("Century bold/italic controls did not author requested styles");
                bool exact = false;
                for (const auto& binding : typelior::font_catalog().bindings()) if (binding.family == "Century" && binding.bold && binding.italic)
                    exact = face.bytes().data() == binding.faces.front().bytes().data();
                if (!exact) throw std::runtime_error("Century controls lost the resolved font instance");
#ifdef TYPELIOR_TEST_CAPTURE
                if (capture) {
                    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window_,0,0,window_.w(),window_.h()));
                    if (!image || fl_write_png((std::string(capture) + ".synthetic-font.png").c_str(), image.get())) throw std::runtime_error("Cannot capture Century fallback UI");
                    PageRenderer renderer; renderer.write_pdf(*left_->layout(), std::string(capture) + ".synthetic-font.pdf");
                }
#endif
            }
        }
#endif
#ifdef TYPELIOR_PAGED_PREVIEW
        enter_stage("styles pane");
        {
            using Action = typelior::StyleCommand;
            auto require_pane = [](bool condition,const char* message) { if (!condition) throw std::runtime_error(message); };
            const auto before_open = document_->snapshot();
            const auto fonts_before = typelior::font_catalog().generation();
            show_styles(); Fl::check();
            require_pane(style_dock_->is_open() && !style_dock_->is_floating() && style_dock_->content().visible_r(),"Styles launcher did not open the docked pane");
            style_pane_->previews(true); Fl::check();
            auto capture_pane = [&](const char* suffix,Fl_Window& target) {
#ifdef TYPELIOR_TEST_CAPTURE
                if (capture) {
                    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&target,0,0,target.w(),target.h()));
                    require_pane(image && !fl_write_png((std::string(capture)+suffix).c_str(),image.get()),"Cannot capture synthetic styles pane");
                }
#else
                (void)suffix; (void)target;
#endif
            };
            capture_pane(".styles-docked.png",window_);
            dock_host_->float_panel(*style_dock_,140,180); style_pane_->layout(); Fl::check();
            require_pane(style_dock_->is_floating() && style_dock_->window() != &window_,"Styles pane did not float");
            capture_pane(".styles-floating.png",*style_dock_->window());
            theme(true); Fl::check(); capture_pane(".styles-dark.png",*style_dock_->window());
            theme(false); dock_host_->dock(*style_dock_,fltk_dock::Side::Right); Fl::check();
            require_pane(document_->snapshot() == before_open && typelior::font_catalog().generation() == fonts_before,
                         "Browsing, previewing or docking styles changed the document/font generation");
            style_pane_->previews(false);
            // Cancel an actual native context menu; right-click must not apply.
            bool canceled_menu = false;
            auto escape_menu = [](void* p) {
                auto* menu = Fl::grab(); if (!menu) return;
                *static_cast<bool*>(p) = true; const auto old = Fl::e_keysym;
                Fl::e_keysym = FL_Escape; smoke_event(FL_KEYDOWN,menu); Fl::e_keysym = old;
            };
            Fl::add_timeout(.02,escape_menu,&canceled_menu);
            const bool picked = style_pane_->menu(*style_buttons_.front().first,typelior::preset_definition(typelior::ParagraphPreset::normal).key);
            Fl::remove_timeout(escape_menu,&canceled_menu);
            require_pane(canceled_menu,"The style context menu did not enter the native menu loop");
            require_pane(!picked,"Escape selected a style context command");
            require_pane(document_->snapshot() == before_open,"Canceling the style context menu authored a change");
            StyleId fixture = 0; ParagraphId following = 0;
            document_->edit("Pane fixture",[&](Edit& edit) {
                NamedStyle style; style.key = "pane-fixture"; style.name = "Pane fixture";
                style.character.family = "Liberation Serif"; style.character.size = 240;
                fixture = edit.add_named_style(style);
                following = edit.append_paragraph("Second use of the pane style."); edit.apply_named_style(following,fixture);
            });
            wait_layout();
            active_ = left_; active_->select({{{1,0}},{{1,0}}}); selection();
            queue_style(Action::apply,"pane-fixture"); Fl::check();
            require_pane(find_paragraph(*document_->snapshot(),1).style_definition == fixture,"Queued pane Apply did not use the stable style key");
            wait_layout();
            const auto before_gallery = document_->snapshot();
            style_action(Action::gallery,"pane-fixture");
            auto* custom = gallery_item("pane-fixture");
            require_pane(custom && style_gallery_->visible(*custom),"Custom style was not added to the real ribbon gallery");
            style_action(Action::gallery,"pane-fixture");
            require_pane(!style_gallery_->visible(*custom) && document_->snapshot() == before_gallery,"Removing gallery membership edited the document");
            style_action(Action::gallery,"pane-fixture");
            require_pane(gallery_item("pane-fixture") == custom && style_gallery_->visible(*custom),"Restoring gallery membership recreated the tile");
            style_action(Action::next_use,"pane-fixture");
            require_pane(active_->selected_paragraph() == following && document_->snapshot() == before_gallery,"Style usage navigation failed or edited text");
            active_->editor().select({{{following,0}},{{following,find_paragraph(*document_->snapshot(),following).text.size()}}});
            CharacterFormatPatch effect; effect.shadow = true; active_->editor().format_characters(effect);
            style_action(Action::update,"pane-fixture");
            require_pane(find_named_style(*document_->snapshot(),fixture).character.shadow == true,"Update style did not capture current character formatting");
            // A style-specific Modify action must target that row, not the caret's
            // unrelated style; Cancel leaves the captured revision unchanged.
            struct PaneDialog { bool observed = false; } dialog_probe;
            auto cancel_style = [](void* p) {
                auto* modal = Fl::modal(); if (!modal) return;
                auto* name = dynamic_cast<Fl_Input*>(font_control(*modal,"Name"));
                auto* cancel = font_control(*modal,"Cancel");
                if (name && cancel) { static_cast<PaneDialog*>(p)->observed = std::string_view(name->value()) == "Pane fixture"; cancel->do_callback(); }
            };
            const auto before_dialog = document_->snapshot();
            Fl::add_timeout(.02,cancel_style,&dialog_probe); style_action(Action::modify,"pane-fixture"); Fl::remove_timeout(cancel_style,&dialog_probe);
            require_pane(dialog_probe.observed && document_->snapshot() == before_dialog,"Style-specific Modify selected the wrong draft or Cancel edited text");
            style_action(Action::remove,"pane-fixture");
            require_pane(!style_gallery_->visible(*custom),"Deleted style retained an actionable gallery tile");
            execute(undo);
            require_pane(find_named_style(*document_->snapshot(),fixture).key == "pane-fixture" && style_gallery_->visible(*custom),"Undo did not restore the style and its retained gallery tile");
            wait_layout();
            // Keep a floating native pane open when the synthetic owner closes;
            // Host must hide it so Fl::run cannot hang on an orphan window.
            dock_host_->float_panel(*style_dock_,140,180);
        }
        enter_stage("DOCX open and save"); test_docx_files();
#endif
        enter_stage("closing synthetic windows");
        Fl::add_timeout(0.2, [](void* p) { static_cast<Fl_Double_Window*>(p)->hide(); }, &window_);
    }
    return Fl::run();
    } catch (const std::exception& error) {
        if (smoke) {
#ifdef TYPELIOR_PAGED_PREVIEW
            const auto range=active_->editor().selection();
            std::cerr<<"Synthetic selection "<<range.first.position.paragraph<<':'<<range.first.position.byte_offset
                <<" -> "<<range.last.position.paragraph<<':'<<range.last.position.byte_offset
                <<", paragraph bytes="<<find_paragraph(*document_->snapshot(),range.last.position.paragraph).text.size()<<'\n';
#endif
            throw std::runtime_error(std::string("Smoke stage ")+stage+": "+error.what());
        }
        throw;
    }
}

