// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/layout.h>
#include <memory>
#include <string>
#include <vector>
namespace typelior {
// goal: Discover installed family metadata and lazily own exact usable face bytes.
// pre: Application owner thread. Windows uses DirectWrite; other builds retain
//      bundled families. Offline/synthetic tests can disable OS discovery.
// result: Bundled families first, then sorted OS families. Resource loads retain
//         collection indices, prefers real B/I faces and synthesizes missing
//         effects explicitly. Unsupported font formats still fail visibly.
// internals: OS metadata stays in this host adapter; Turjan receives only immutable
//            FontBindings. No system font is copied into application resources.
class FontCatalog {
public:
    explicit FontCatalog(bool system_fonts = true);
    ~FontCatalog();
    const std::vector<std::string>& families() const;
    void ensure(const turjan::CharacterStyle& style);
    // Load owning resources without retaining them or changing generation; previews
    // can discard these bytes without expanding the document's resource catalog.
    turjan::FontBinding load(const turjan::CharacterStyle& style) const;
    // Apply validated document altName policy only for unavailable families;
    // bindings keep authored names and alias caches retire when policy changes.
    void ensure_document(const turjan::Snapshot& state);
    std::vector<turjan::FontBinding> bindings() const;
    std::size_t generation() const;
private:
    struct Data;
    std::unique_ptr<Data> data_;
};
// GUI-thread application catalog; smoke pins discovery off before first use.
FontCatalog& font_catalog();
void use_system_fonts(bool enabled);
}
