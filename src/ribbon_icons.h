// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "ribbon-icon-data.h"
#include <string>
#include <cstdint>
#include <iomanip>
#include <sstream>

namespace typelior::icons {
// Original compact list artwork; theme tokens match the shared ribbon icons.
inline constexpr const char* list_bullets=R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><g fill="#212121"><circle cx="4" cy="6" r="1.5"/><circle cx="4" cy="12" r="1.5"/><circle cx="4" cy="18" r="1.5"/></g><path d="M9 6H21M9 12H21M9 18H21" stroke="#212121" stroke-width="1.4"/></svg>)";
inline constexpr const char* list_numbered=R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><path d="M3 3L5 2V7M3 7H7M3 11C3 8 7 8 7 11L3 14H7M3 18C7 16 8 20 5 20C8 20 7 24 3 22M10 5H22M10 12H22M10 19H22" fill="none" stroke="#212121" stroke-width="1.2"/></svg>)";
// Keep checked-in MIT artwork unchanged. Recolor its theme tokens at runtime for
// contrast; SvgButton retains DPI/disabled/selected rendering and image ownership.
inline std::string themed(const char* svg, bool dark) {
    std::string result(svg);
    const std::string from[]{"#212121","#1473b4","#c4314b","#fafafa"};
    const std::string to[]{dark ? "#e5e9ef" : "#303b4b",dark ? "#69bfff" : "#1473b4",dark ? "#ff8b91" : "#c4314b",dark ? "#1f1f1f" : "#fafafa"};
    for(std::size_t token=0;token<4;++token) {
        std::size_t at=0;
        while((at=result.find(from[token],at))!=std::string::npos) {
            result.replace(at,from[token].size(),to[token]);
            at+=to[token].size();
        }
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
