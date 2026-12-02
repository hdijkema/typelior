// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
#include <optional>
#include <string_view>
namespace typelior {
class Presentation;
enum class StyleAction { save, apply, remove };
struct StyleChange { StyleAction action; turjan::NamedStyle definition; };
// goal: Edit an owned draft with native FLTK controls, without changing Document.
// pre: GUI thread; snapshot/Presentation live for this modal call.
// result: Valid definition/action or null on Cancel/Escape/close. Caller commits
//         against the captured revision, applying text targets atomically.
// internals: Existing/virtual preset choices, optional inherited properties and a
//            native illustrative preview. This is a host dialog, not a new widget.
std::optional<StyleChange> edit_styles(const turjan::Snapshot& state, turjan::StyleId selected,
    Presentation& presentation, bool dark, std::string_view selected_key = {}, bool create = false);
}
