// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/text_editor.h>
#include <iostream>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool failed=false; try { action(); } catch(const std::invalid_argument&) { failed=true; }
    require(failed,"Invalid typography was accepted");
}
}
// Canonical inheritance/mixed/typing/history, independent of fonts, UI and IO.
int main() {
    try {
        auto document=std::make_shared<Document>(); TextEditor editor(document);
        editor.insert("a\xCC\x81" "bcde");
        const auto text=find_paragraph(*document->snapshot(),1).text;
        const auto initial=document->snapshot();
        CharacterFormatPatch format;
        format.scale_percent=95; format.tracking=12; format.baseline_raise=-40;
        format.kerning=KerningMode::threshold; format.kerning_minimum=240;
        editor.select({{{1,0}},{{1,3}}}); editor.format_characters(format);
        const auto changed=document->snapshot();
        const auto query=editor.character_format();
        require(query.scale_percent==95 && query.tracking==12 && query.baseline_raise== -40 &&
                query.kerning==KerningMode::threshold && query.kerning_minimum==240,"Selected typography query lost properties");
        require(find_paragraph(*changed,1).text==text && find_paragraph(*initial,1).characters.empty(),"Typography mutated UTF-8/old snapshots");
        editor.select_all(); const auto mixed=editor.character_format();
        require(!mixed.scale_percent && !mixed.tracking && !mixed.baseline_raise && !mixed.kerning && !mixed.kerning_minimum,
                "Mixed typography became the first run's value");
        require(document->undo() && find_paragraph(*document->snapshot(),1).characters.empty(),"Typography did not undo atomically");
        require(document->redo() && find_paragraph(*document->snapshot(),1).characters==find_paragraph(*changed,1).characters,"Typography redo lost spans");
        editor.select({{{1,text.size()}},{{1,text.size()}}});
        const auto before_typing=document->snapshot(); editor.format_characters(format);
        require(document->snapshot()==before_typing && editor.insertion_style().tracking==12,"Pending typography authored a revision");
        editor.insert("x"); require(character_style_at(find_paragraph(*document->snapshot(),1),text.size()).scale_percent==95,"Typing lost pending typography");
        editor.select_all(); const auto before_invalid=document->snapshot();
        auto invalid=format; invalid.scale_percent=0; rejects([&] { editor.format_characters(invalid); });
        invalid=format; invalid.tracking=4001; rejects([&] { editor.format_characters(invalid); });
        invalid=format; invalid.kerning=static_cast<KerningMode>(7); rejects([&] { editor.format_characters(invalid); });
        invalid=format; invalid.kerning_minimum=-1; rejects([&] { editor.format_characters(invalid); });
        require(document->snapshot()==before_invalid,"Invalid typography published partial changes");
        StyleId base=0,child=0;
        document->edit("Define typography",[&](Edit& edit) {
            NamedStyle a; a.name="Typography base"; a.character=format; base=edit.add_named_style(a);
            NamedStyle b; b.name="Typography child"; b.based_on=base; b.character.tracking=0; child=edit.add_named_style(b);
        });
        document->edit("Change inherited scale",[&](Edit& edit) {
            auto a=find_named_style(edit.state(),base); a.character.scale_percent=110; edit.update_named_style(a);
        });
        const auto inherited=resolve_named_style(*document->snapshot(),child).character;
        require(inherited.scale_percent==110 && inherited.tracking==0 && inherited.baseline_raise== -40 && inherited.kerning_minimum==240,
                "Style inheritance lost explicit zero or an inherited typography property");
        require(apply_character_patch(inherited,character_patch(inherited))==inherited,"Complete typing patch omitted typography");
        std::cout<<"PASS inherited/mixed/pending character typography and exact history\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
