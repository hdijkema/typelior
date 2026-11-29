// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
namespace typelior::icons {
// Original simple SVG geometry; SvgButton owns DPI-aware rasterized images.
inline constexpr auto paste = R"(<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32"><path d="M7 7h18v23H7z" fill="#dcecff" stroke="#37699d" stroke-width="2"/><path d="M12 3h8v7h-8z" fill="#efbb53" stroke="#86682d"/><path d="M12 16h9M12 21h9" stroke="#37699d" stroke-width="2"/></svg>)";
inline constexpr auto table = R"(<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32"><path d="M3 5h26v23H3z" fill="#e6f1ff" stroke="#37699d" stroke-width="2"/><path d="M3 5h26v7H3z" fill="#5e8fc7"/><path d="M12 12v16M21 12v16M3 20h26" stroke="#37699d" stroke-width="1.5"/></svg>)";
inline constexpr auto remove_table = R"(<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32"><path d="M3 5h23v22H3zM3 12h23M3 20h23M11 5v22M19 5v22" fill="#e6f1ff" stroke="#37699d"/><path d="M20 20l10 10M30 20L20 30" stroke="#c64242" stroke-width="3"/></svg>)";
}
