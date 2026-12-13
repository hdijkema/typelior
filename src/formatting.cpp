// SPDX-License-Identifier: LGPL-3.0-or-later
#include "formatting.h"
#ifdef TYPELIOR_PAGED_PREVIEW
#include "font_catalog.h"
#endif

namespace typelior {
// Headless policy stays deterministic; only the UI build discovers OS metadata.
const std::vector<std::string>& font_families() {
#ifdef TYPELIOR_PAGED_PREVIEW
    return font_catalog().families();
#else
    static const std::vector<std::string> families{"Liberation Serif", "Liberation Sans", "Liberation Mono"};
    return families;
#endif
}

} // namespace typelior
