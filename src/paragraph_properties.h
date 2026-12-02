// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
namespace typelior {
class Presentation;
// goal: Edit a private paragraph or tab-stop group using native modal controls.
// pre: GUI thread; borrowed snapshot/presentation and owned draft outlive the call.
// result: Validated OK replaces only layout/tabs; Cancel preserves the draft.
// internals: Local copies compose property_ui::Dialog and canonical StylePreview.
//            Selection absence means keep; definition absence means inherit.
bool edit_paragraph_properties(turjan::NamedStyle& draft,const turjan::Snapshot& state,Presentation& text,bool dark,bool selection);
bool edit_tab_properties(turjan::NamedStyle& draft,const turjan::Snapshot& state,Presentation& text,bool dark,bool selection);
}
