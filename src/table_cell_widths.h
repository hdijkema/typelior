// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/structure.h>
namespace typelior {
// goal: Resize selected cell spans in the existing shared column grid.
// pre: Valid table, resolved positive widths, owned target stories, positive twips.
// result: Private validated widths; throws on overlapping unequal spans or an
//         impossible percent allocation. No model/history/GUI side effects.
// internals: Deduplicate column intervals, scale each proportionally with exact
//            cumulative rounding, then redistribute uncovered columns for percent.
std::vector<turjan::Twips> cell_column_widths(const turjan::Table& table,
    const std::vector<turjan::Twips>& widths,const std::vector<turjan::StoryId>& targets,
    turjan::Twips requested,bool percent);
}
