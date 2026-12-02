// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
namespace typelior {
class Presentation;
enum class StylePropertyPage { font, paragraph, tabs };
// Resolve an owned private definition for illustrative UI previews/validation.
// Does not publish a revision or allocate a canonical document identity.
turjan::ParagraphStyle style_draft_values(const turjan::Snapshot& state, const turjan::NamedStyle& draft);
// goal: Edit one property group in a nested native modal dialog.
// pre: GUI thread, immutable snapshot and private owned draft; Presentation outlives call.
// result: OK replaces only this group; Cancel/Escape/close preserves the draft.
// internals: Native font/paragraph/tab controls and reusable tri-state checkbox;
//            optional engine values remain inheritance, never inferred booleans.
//            In selection mode, absent font/paragraph/tab values mean keep existing.
bool edit_style_properties(StylePropertyPage page, turjan::NamedStyle& draft,
    const turjan::Snapshot& state, Presentation& presentation, bool dark, bool selection = false);
}
