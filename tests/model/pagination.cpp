// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/formatting.h"
#include <turjan/text_editor.h>
#include <iostream>
using namespace turjan;
namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
}
// Test authored properties/history/inheritance separately from line/page geometry.
int main() {
    try {
        auto document=std::make_shared<Document>(); TextEditor editor(document);
        editor.insert("first\nsecond"); const auto second=document->snapshot()->paragraphs[1]->id;
        const auto initial=document->snapshot();
        typelior::ParagraphFormatPatch patch; patch.keep_with_next=true; patch.keep_lines=true; patch.widow_control=true;
        typelior::apply_format(*document,{{{1,0}},{{1,0}}},patch);
        auto values=typelior::paragraph_format(document->snapshot(),{{{1,0}},{{1,0}}});
        require(values.keep_with_next==true && values.keep_lines==true && values.widow_control==true,"Direct pagination was not queried");
        values=typelior::paragraph_format(document->snapshot(),{{{1,0}},{{second,1}}});
        require(!values.keep_with_next && !values.keep_lines && !values.widow_control,"Mixed pagination used the first paragraph's value");
        document->undo(); require(document->snapshot()->paragraphs[0]->style==initial->paragraphs[0]->style,"Pagination Undo lost original style");
        document->redo();
        StyleId base=0,child=0,off=0;
        document->edit("Inherited pagination",[&](Edit& edit) {
            NamedStyle a; a.name="Flow base"; a.layout.keep_with_next=true; a.layout.keep_lines=true; a.layout.widow_control=true;
            base=edit.add_named_style(a);
            NamedStyle b; b.name="Flow child"; b.based_on=base; child=edit.add_named_style(b);
            b.id=0; b.name="Flow off"; b.key=""; b.layout.keep_with_next=false; b.layout.keep_lines=false; b.layout.widow_control=false; off=edit.add_named_style(b);
            edit.apply_named_style(second,child);
        });
        require(find_paragraph(*document->snapshot(),second).style.layout.keep_lines,"Derived paragraph did not inherit flow");
        const auto explicit_off=resolve_named_style(*document->snapshot(),off).layout;
        require(!explicit_off.keep_with_next && !explicit_off.keep_lines && !explicit_off.widow_control,"Explicit false did not override inherited true");
        document->edit("Update base",[&](Edit& edit) {
            auto a=find_named_style(edit.state(),base); a.layout.keep_with_next=false; edit.update_named_style(a);
        });
        require(!find_paragraph(*document->snapshot(),second).style.layout.keep_with_next,"Linked paragraph did not follow its base");
        editor.select({{{second,3}},{{second,3}}}); editor.insert("\n");
        require(find_paragraph(*document->snapshot(),editor.selection().last.position.paragraph).style.layout.keep_lines,"Paragraph split lost flow");
        std::cout<<"PASS direct/mixed pagination, inheritance, explicit false, history and split\n";
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
