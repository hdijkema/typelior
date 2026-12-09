// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/document.h>
#include <turjan/text_editor.h>
#include <turjan/docx.h>
#include "../../src/checkpoint_codec.h"
#include <iostream>
using namespace turjan;
namespace {
void require(bool v,const char* message) {if(!v) throw std::runtime_error(message);}
}
// Test explicit none versus inheritance, mixed selection and complete recovery,
// independently of font availability or a particular GSUB implementation.
int main() {
    try {
        auto d=std::make_shared<Document>();StyleId base=0,child=0;ParagraphId second=0;
        d->edit("Ligature hierarchy",[&](Edit& e) {
            NamedStyle a;a.name="Base";a.character.ligatures=LigatureMode::standard_contextual;base=e.add_named_style(a);
            NamedStyle b;b.name="Child";b.based_on=base;child=e.add_named_style(b);
            e.insert({1,0},"office affinity");e.apply_named_style(1,child);
            b.id=0;b.name="Explicit none";b.character.ligatures=LigatureMode::none;
            const auto off=e.add_named_style(b);second=e.append_paragraph("office affinity");e.apply_named_style(second,off);
        });
        require(find_paragraph(*d->snapshot(),1).style.character.ligatures==LigatureMode::standard_contextual && find_paragraph(*d->snapshot(),second).style.character.ligatures==LigatureMode::none,"Ligature inheritance/explicit none failed");
        const auto initial=d->snapshot();
        d->edit("Base change",[&](Edit& e) {auto a=find_named_style(e.state(),base);a.character.ligatures=LigatureMode::all;e.update_named_style(a);});
        require(find_paragraph(*d->snapshot(),1).style.character.ligatures==LigatureMode::all && find_paragraph(*d->snapshot(),second).style.character.ligatures==LigatureMode::none,"Child ligature override did not survive base edit");d->undo();
        TextEditor editor(d);editor.select({{{1,0}},{{1,6}}});CharacterFormatPatch off;off.ligatures=LigatureMode::none;editor.format_characters(off);
        editor.select({{{1,0}},{{1,10}}});require(!editor.character_format().ligatures,"Mixed ligature selection showed a single value");
        editor.select({{{1,2}},{{1,2}}});require(editor.character_format().ligatures==LigatureMode::none,"Caret lost explicit none");editor.insert("X");require(character_style_at(find_paragraph(*d->snapshot(),1),2).ligatures==LigatureMode::none,"Typing lost ligature style");d->undo();d->undo();
        require(find_paragraph(*d->snapshot(),1).characters==find_paragraph(*initial,1).characters,"Ligature Undo lost original runs");
        d->edit("All valid policies",[](Edit& e) {for(unsigned mask=0;mask<16;++mask) {const auto id=e.append_paragraph("fi fl ff st");CharacterFormatPatch c;c.ligatures=static_cast<LigatureMode>(mask);e.format_characters(id,0,11,c);}});
        const auto payload=typelior::encode_checkpoint(d->checkpoint());Document restored(typelior::decode_checkpoint(payload));require(typelior::encode_checkpoint(restored.checkpoint())==payload,"Ligature recovery bytes changed");
        const auto encoded=export_docx(d->snapshot());Document reopened(import_docx(encoded.bytes).checkpoint);
        for(std::size_t i=0;i<d->snapshot()->paragraphs.size();++i) {
            const auto& p=*d->snapshot()->paragraphs[i];const auto& q=*reopened.snapshot()->paragraphs[i];
            for(std::size_t at=0;at<=p.text.size();++at)require(character_style_at(p,at).ligatures==character_style_at(q,at).ligatures,"DOCX lost a ligature policy");
        }
        auto bad=payload;bad.pop_back();bool rejected=false;try {(void)typelior::decode_checkpoint(bad);}catch(const std::invalid_argument&) {rejected=true;}require(rejected,"Truncated ligature payload accepted");
        d->edit("Empty legacy default override",[](Edit& e) {e.erase(1,0,find_paragraph(e.state(),1).text.size());auto style=find_paragraph(e.state(),1).style;style.character.ligatures=LigatureMode::font_default;style.character_origin=StyleOrigin::direct;e.set_style(1,style);});
        rejected=false;try {(void)export_docx(d->snapshot());}catch(const DocxUnsupported& e) {for(const auto& issue:e.issues()) rejected|=issue.code=="ligature-font-default";}
        require(rejected,"Empty inherited shaper-default override was silently lost");d->undo();
        const auto before=d->snapshot();rejected=false;
        try {d->edit("Invalid ligatures",[](Edit& e) {CharacterFormatPatch c;c.ligatures=static_cast<LigatureMode>(17);e.format_characters(1,0,1,c);});}catch(const std::invalid_argument&) {rejected=true;}
        require(rejected && d->snapshot()==before,"Invalid ligature edit published state");
        std::cout<<"PASS ligatures: inheritance/none, mixed/caret/typing, base edits, Undo, all masks, DOCX and recovery\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
