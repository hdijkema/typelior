// SPDX-License-Identifier: LGPL-3.0-or-later
#include <turjan/document.h>
#include <algorithm>
#include <array>
#include <iostream>

using namespace turjan;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class Action> void rejects(Action action) {
    bool failed = false;
    try { action(); } catch (const std::invalid_argument&) { failed = true; }
    require(failed, "Invalid image input was accepted");
}
}

// Qualify resource ownership without image codecs, a GUI, fonts or storage.
int main() {
    try {
        Document document;
        std::array<std::uint8_t, 16> pixels{255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 0, 255, 255, 255, 255};
        const auto expected = pixels;
        ObjectId id = 0;
        document.edit("Owned RGBA image", [&](Edit& edit) {
            const auto anchor = edit.add_bookmark("image", {{{1, 0}}, {{1, 0}}});
            id = edit.add_image(anchor, {0, 0, 1440, 1440}, 2, 2, pixels);
        });
        const auto snapshot = document.snapshot();
        const auto image = find_object(*snapshot, id).image;
        pixels.fill(0);
        require(image && image->width() == 2 && image->height() == 2 &&
            std::equal(image->pixels().begin(), image->pixels().end(), expected.begin()), "Caller buffer aliases authored pixels");
        document.edit("Unrelated typing", [](Edit& edit) { edit.insert({1, 0}, "x"); });
        require(find_object(*document.snapshot(), id).image == image, "Unrelated edit copied the complete pixel resource");
        document.edit("Remove image", [&](Edit& edit) { edit.remove_anchored_object(id); });
        require(document.snapshot()->objects.empty() && image->pixels()[0] == 255, "Removal invalidated a retained image snapshot");
        require(document.undo() && find_object(*document.snapshot(), id).image == image, "Undo did not restore exact resource ownership");
        require(document.redo() && document.snapshot()->objects.empty(), "Redo retained removed image object");
        document.undo();
        Document imported(document.checkpoint());
        const auto copy = find_object(*imported.snapshot(), id).image;
        require(copy != image && std::equal(copy->pixels().begin(), copy->pixels().end(), image->pixels().begin()),
            "Checkpoint import did not independently own pixels");
        const auto unchanged = document.snapshot();
        for (const auto size : {0u, 8193u, 0xffffffffu}) rejects([&] {
            document.edit("Invalid image", [&](Edit& edit) { edit.add_image(find_object(edit.state(), id).anchor, {}, size, 2, pixels); });
        });
        rejects([&] { ImageData oversized(8192, 8192, {}); });
        rejects([&] { ImageData truncated(2, 2, std::span<const std::uint8_t>(pixels).first(15)); });
        require(document.snapshot() == unchanged, "Invalid image input published a revision");
        auto forged = std::make_shared<DocumentState>(*unchanged);
        forged->objects[0].kind = AnchoredKind::text_box;
        rejects([&] { Document invalid({forged, document.checkpoint().next_id}); });
        std::cout << "PASS RGBA ownership, alpha bytes, snapshots/history, import isolation and image bounds\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
