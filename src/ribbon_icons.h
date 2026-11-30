// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "ribbon-icon-data.h"
#include <string>

namespace typelior::icons {
// Keep checked-in MIT artwork unchanged. Recolor its foreground at runtime for
// contrast; SvgButton retains DPI/disabled/selected rendering and image ownership.
inline std::string themed(const char* svg, bool dark) {
    std::string result(svg);
    const std::string from = "#212121", to = dark ? "#e5e9ef" : "#303b4b";
    std::size_t at = 0;
    while ((at = result.find(from, at)) != std::string::npos) {
        result.replace(at, from.size(), to);
        at += to.size();
    }
    return result;
}
}
