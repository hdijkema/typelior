// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "ribbon-icon-data.h"
#include <string>
#include <cstdint>
#include <iomanip>
#include <sstream>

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
// Add a host-owned last-color swatch to a runtime copy; pinned source SVG stays
// unchanged. Automatic/no-highlight retains the outline rather than a false RGB.
inline std::string accented(const char* svg,bool dark,std::uint32_t color,bool marking) {
    auto result = themed(svg,dark);
    if (color >= 0x1000000) return result;
    std::ostringstream rgb; rgb << '#' << std::hex << std::setfill('0') << std::setw(6) << color;
    const auto at = result.rfind("</svg>");
    const auto shape = marking ? "<path d=\"M9 14H15V16.8L9 19.8Z\" fill=\"" : "<rect x=\"5\" y=\"17\" width=\"14\" height=\"3\" fill=\"";
    result.insert(at,std::string(shape)+rgb.str()+"\"/>");
    return result;
}

}
