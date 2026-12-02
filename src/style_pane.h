// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
class Fl_Group;
class Fl_Widget;
namespace typelior {
class Presentation;
enum class StyleCommand { apply, modify, rename, update, next_use, remove, gallery, create, clear };
struct StyleEntry {
    turjan::NamedStyle definition;
    turjan::ParagraphStyle resolved;
    std::size_t uses = 0;
    bool gallery = false, removable = false;
    bool operator==(const StyleEntry&) const = default;
};
// Host workflow controller over existing FLTK table/cell controls, not another style
// model/widget. Dock Host owns widget(); destroy this controller before that Host.
// Menus queue host commands by stable style key. No document edits or persistence.
class StylePane {
public:
    using Dispatch = std::function<void(StyleCommand,std::string)>;
    StylePane(Presentation& text,Dispatch dispatch);
    ~StylePane();
    Fl_Group& widget();
    // Returns false while a native modal/grab prevents safe row/menu rebuilding;
    // caller retries. Setters, selection and preview browsing never author text.
    bool refresh(std::vector<StyleEntry> entries,std::string selected,bool dark);
    void layout(); // After dock/floating bounds change; bounded visible previews.
    bool menu(Fl_Widget& anchor,std::string key); // Same actions as row dropdowns.
    void previews(bool enabled);
    bool previews() const;
    void retranslate();
private:
    struct Data;
    std::unique_ptr<Data> data_;
};
}
