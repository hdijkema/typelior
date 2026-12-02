// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/formatting.h"
#include <turjan/text_editor.h>
#include <iostream>
#include <stdexcept>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
}
// Test canonical inheritance and host targeting with no fonts, widgets or IO.
int main() {
    try {
        auto document=std::make_shared<Document>(); TextEditor editor(document);
        editor.insert("first\nsecond"); const auto second=document->snapshot()->paragraphs[1]->id;
        const auto initial=document->snapshot();
        typelior::ParagraphFormatPatch patch; patch.line_spacing=LineSpacing{LineSpacingRule::exact,290};
        typelior::apply_format(*document,{{{1,0}},{{1,0}}},patch);
        const auto formatted=document->snapshot();
        require(typelior::paragraph_format(formatted,{{{1,0}},{{1,0}}}).line_spacing==patch.line_spacing,"Direct spacing query lost its mode/amount");
        require(!typelior::paragraph_format(formatted,{{{1,0}},{{second,1}}}).line_spacing,"Mixed line spacing became the first paragraph's value");
        require(find_paragraph(*initial,1).style.layout.line_spacing==LineSpacing{},"Spacing mutated a retained snapshot");
        document->undo(); require(find_paragraph(*document->snapshot(),1).style==find_paragraph(*initial,1).style,"Spacing undo lost original style");
        document->redo(); require(find_paragraph(*document->snapshot(),1).style==find_paragraph(*formatted,1).style,"Spacing redo lost its value");
        for(const auto bad : {LineSpacing{LineSpacingRule::exact,0},LineSpacing{LineSpacingRule::multiple,32761},LineSpacing{static_cast<LineSpacingRule>(7),240}}) {
            const auto before=document->snapshot(); patch.line_spacing=bad; bool rejected=false;
            try { typelior::apply_format(*document,{{{1,0}},{{second,1}}},patch); } catch(const std::invalid_argument&) { rejected=true; }
            require(rejected && document->snapshot()==before,"Invalid spacing published partial changes");
        }
        StyleId base=0,child=0,explicit_single=0;
        document->edit("Inherited line spacing",[&](Edit& edit) {
            NamedStyle a; a.name="Spacing base"; a.layout.line_spacing=LineSpacing{LineSpacingRule::multiple,480}; base=edit.add_named_style(a);
            NamedStyle b; b.name="Spacing child"; b.based_on=base; child=edit.add_named_style(b);
            NamedStyle c; c.name="Explicit single"; c.based_on=base; c.layout.line_spacing=LineSpacing{}; explicit_single=edit.add_named_style(c);
            edit.apply_named_style(second,child);
        });
        document->edit("Change spacing base",[&](Edit& edit) {
            auto a=find_named_style(edit.state(),base); a.layout.line_spacing=LineSpacing{LineSpacingRule::at_least,400}; edit.update_named_style(a);
        });
        require(find_paragraph(*document->snapshot(),second).style.layout.line_spacing==LineSpacing{LineSpacingRule::at_least,400},"Linked paragraph did not follow base spacing");
        require(resolve_named_style(*document->snapshot(),explicit_single).layout.line_spacing==LineSpacing{},"Explicit single did not override inherited double");
        editor.select({{{second,3}},{{second,3}}}); editor.insert("\n");
        const auto split=editor.selection().last.position.paragraph;
        require(find_paragraph(*document->snapshot(),split).style.layout.line_spacing==LineSpacing{LineSpacingRule::at_least,400},"Paragraph split lost spacing");
        Document restored(document->checkpoint()); require(find_paragraph(*restored.snapshot(),split).style.layout==find_paragraph(*document->snapshot(),split).style.layout,"Checkpoint import lost spacing");
        std::cout<<"PASS direct/mixed/inherited line spacing, exact history, split and atomic validation\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
