// SPDX-License-Identifier: LGPL-3.0-or-later
#include "font_catalog.h"
#include "fonts.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <limits>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <dwrite.h>
#include <dwrite_3.h>
#include <wrl/client.h>
#endif

namespace typelior {
using namespace turjan;
namespace {
bool discover = true;
#ifdef _WIN32
using Microsoft::WRL::ComPtr;
void checked(HRESULT result, const char* message) { if (FAILED(result)) throw std::runtime_error(message); }
std::string utf8(const std::wstring& value) {
    const auto size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (!size) throw std::runtime_error("Invalid Windows font family name");
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(), size, nullptr, nullptr);
    return result;
}
#endif
}
struct FontCatalog::Data {
    std::map<std::string,std::string> alternatives;
    std::vector<std::string> families;
    std::vector<FontBinding> bindings = preview_fonts();
    std::size_t generation = 0;
#ifdef _WIN32
    ComPtr<IDWriteFactory> factory;
    ComPtr<IDWriteFontCollection> collection;
    std::map<std::string, UINT32> indexes;
#endif
};

// Enumerate names only; font data is acquired only after an actual family/style use.
FontCatalog::FontCatalog(bool system_fonts) : data_(std::make_unique<Data>()) {
    data_->families = {"Liberation Serif", "Liberation Sans", "Liberation Mono"};
#ifdef _WIN32
    if (!system_fonts) return;
    checked(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(data_->factory.GetAddressOf())), "Cannot initialize Windows font discovery");
    checked(data_->factory->GetSystemFontCollection(&data_->collection, TRUE), "Cannot read installed fonts");
    std::vector<std::string> names;
    for (UINT32 i = 0; i < data_->collection->GetFontFamilyCount(); ++i) {
        ComPtr<IDWriteFontFamily> family; ComPtr<IDWriteLocalizedStrings> labels;
        checked(data_->collection->GetFontFamily(i, &family), "Cannot read font family");
        checked(family->GetFamilyNames(&labels), "Cannot read font family name");
        UINT32 at = 0; BOOL found = FALSE;
        checked(labels->FindLocaleName(L"en-us", &at, &found), "Cannot select font family name");
        if (!found) at = 0;
        UINT32 length = 0; checked(labels->GetStringLength(at, &length), "Cannot measure font family name");
        std::wstring value(length + 1, L'\0'); checked(labels->GetString(at, value.data(), length + 1), "Cannot decode font family name"); value.resize(length);
        auto name = utf8(value);
        if (std::find(data_->families.begin(), data_->families.end(), name) != data_->families.end()) continue;
        data_->indexes.emplace(name, i); names.push_back(std::move(name));
    }
    std::sort(names.begin(), names.end()); names.erase(std::unique(names.begin(), names.end()), names.end());
    data_->families.insert(data_->families.end(), names.begin(), names.end());
#else
    (void)system_fonts;
#endif
}
FontCatalog::~FontCatalog() = default;
const std::vector<std::string>& FontCatalog::families() const { return data_->families; }
std::vector<FontBinding> FontCatalog::bindings() const { return data_->bindings; }
std::size_t FontCatalog::generation() const { return data_->generation; }

// Prefer real matching faces; retain explicit engine synthesis for missing effects.
void FontCatalog::ensure(const CharacterStyle& style) {
    for (const auto& binding : data_->bindings) if (binding.family == style.family && binding.bold == style.bold && binding.italic == style.italic) return;
    data_->bindings.push_back(load(style)); ++data_->generation;
}

// Preview callers retain only their returned resource, not the document catalog.
FontBinding FontCatalog::load(const CharacterStyle& style) const {
    for (const auto& binding : data_->bindings) if (binding.family == style.family && binding.bold == style.bold && binding.italic == style.italic) return binding;
    if(std::find(data_->families.begin(),data_->families.end(),style.family)==data_->families.end()) {
        const auto alternative=data_->alternatives.find(style.family);
        if(alternative!=data_->alternatives.end()) {
            auto resolved=style;resolved.family=alternative->second;
            auto binding=load(resolved);binding.family=style.family;return binding;
        }
    }
#ifdef _WIN32
    const auto known = data_->indexes.find(style.family);
    if (known == data_->indexes.end()) throw std::invalid_argument("Font family is unavailable: " + style.family);
    ComPtr<IDWriteFontFamily> family; checked(data_->collection->GetFontFamily(known->second, &family), "Cannot open font family");
    ComPtr<IDWriteFont> selected;
    int score = std::numeric_limits<int>::max();
    for (UINT32 i = 0; i < family->GetFontCount(); ++i) {
        ComPtr<IDWriteFont> candidate; checked(family->GetFont(i, &candidate), "Cannot open font face");
        if (candidate->GetSimulations() != DWRITE_FONT_SIMULATIONS_NONE) continue;
        const bool bold = candidate->GetWeight() >= DWRITE_FONT_WEIGHT_SEMI_BOLD;
        const bool italic = candidate->GetStyle() != DWRITE_FONT_STYLE_NORMAL;
        const auto mismatches = (bold != style.bold ? 1 : 0) + (italic != style.italic ? 1 : 0);
        const auto distance = mismatches * 100000 + std::abs(static_cast<int>(candidate->GetWeight()) - (style.bold ? 700 : 400)) + 100 * std::abs(static_cast<int>(candidate->GetStretch()) - 5);
        if (distance < score) { selected = candidate; score = distance; }
    }
    if (!selected) throw std::invalid_argument("No usable face for requested style: " + style.family);
    const FontSynthesis synthesis{style.bold && selected->GetWeight() < DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                  style.italic && selected->GetStyle() == DWRITE_FONT_STYLE_NORMAL};
    ComPtr<IDWriteFontFace> face; checked(selected->CreateFontFace(&face), "Cannot create font face");
    const auto type = face->GetType();
    if (type != DWRITE_FONT_FACE_TYPE_TRUETYPE && type != DWRITE_FONT_FACE_TYPE_CFF && type != DWRITE_FONT_FACE_TYPE_OPENTYPE_COLLECTION)
        throw std::invalid_argument("Font format is not supported by the document engine: " + style.family);
    std::vector<FontVariation> variations;
    ComPtr<IDWriteFontFace5> variable;
    if (SUCCEEDED(face.As(&variable)) && variable->HasVariations()) {
        std::vector<DWRITE_FONT_AXIS_VALUE> axes(variable->GetFontAxisValueCount());
        checked(variable->GetFontAxisValues(axes.data(), static_cast<UINT32>(axes.size())), "Cannot read font variation coordinates");
        ComPtr<IDWriteFontResource> resource;
        checked(variable->GetFontResource(&resource), "Cannot read font variation ranges");
        std::vector<DWRITE_FONT_AXIS_RANGE> ranges(resource->GetFontAxisCount());
        checked(resource->GetFontAxisRanges(ranges.data(), static_cast<UINT32>(ranges.size())), "Cannot read font axis ranges");
        for (const auto& axis : axes) {
            const auto range = std::find_if(ranges.begin(), ranges.end(), [&](const auto& item) { return item.axisTag == axis.axisTag; });
            // DirectWrite includes static descriptors; only actual fvar axes belong in HB/FT.
            if (range == ranges.end() || range->minValue == range->maxValue) continue;
            const auto tag = static_cast<std::uint32_t>(axis.axisTag);
            variations.push_back({((tag & 255) << 24) | ((tag & 0xff00) << 8) | ((tag >> 8) & 0xff00) | ((tag >> 24) & 255), axis.value});
        }
    }
    UINT32 count = 0; checked(face->GetFiles(&count, nullptr), "Cannot identify font resource");
    if (count != 1) throw std::invalid_argument("Multi-file font faces are not yet supported");
    ComPtr<IDWriteFontFile> file; checked(face->GetFiles(&count, file.GetAddressOf()), "Cannot open font resource");
    const void* key = nullptr; UINT32 key_size = 0;
    checked(file->GetReferenceKey(&key, &key_size), "Cannot identify font data");
    ComPtr<IDWriteFontFileLoader> loader; ComPtr<IDWriteFontFileStream> stream;
    checked(file->GetLoader(&loader), "Cannot access font data loader");
    checked(loader->CreateStreamFromKey(key, key_size, &stream), "Cannot access font data");
    UINT64 size = 0; checked(stream->GetFileSize(&size), "Cannot measure font data");
    if (!size || size > 128 * 1024 * 1024) throw std::invalid_argument("Font resource exceeds supported size");
    const void* bytes = nullptr; void* context = nullptr;
    checked(stream->ReadFileFragment(&bytes, 0, size, &context), "Cannot read font data");
    struct Fragment { IDWriteFontFileStream* stream; void* context; ~Fragment() { stream->ReleaseFileFragment(context); } } fragment{stream.Get(),context};
    FontBinding binding{style.family, style.bold, style.italic, {FontFace(std::span(static_cast<const std::uint8_t*>(bytes), static_cast<std::size_t>(size)), face->GetIndex(), variations, synthesis)}};
    // Explicit Latin fallback is part of the immutable job resources.
    for (const auto& fallback : data_->bindings) if (fallback.family == "Liberation Serif" && fallback.bold == style.bold && fallback.italic == style.italic) { binding.faces.push_back(fallback.faces.front()); break; }
    return binding;
#else
    throw std::invalid_argument("OS font discovery is not available on this platform");
#endif
}

// Only used defaults/direct spans need bytes; unused definitions remain metadata.
void FontCatalog::ensure_document(const Snapshot& state) {
    if(data_->alternatives!=state->font_alternates) {
        // Retire only fallback bindings when switching document policy. Actual
        // installed/bundled families remain valid immutable resources.
        std::erase_if(data_->bindings,[&](const auto& binding) {
            return std::find(data_->families.begin(),data_->families.end(),binding.family)==data_->families.end() &&
                (data_->alternatives.contains(binding.family) || state->font_alternates.contains(binding.family));
        });
        data_->alternatives=state->font_alternates;++data_->generation;
    }
    for (const auto& paragraph : state->paragraphs) {
        ensure(paragraph->style.character);
        for (const auto& span : paragraph->characters) ensure(span.style);
    }
    for(const auto& object:state->objects) if(object.note_marker) ensure(object.note_marker->style);
    for(const auto& list:state->lists) if(list.marker) ensure(*list.marker);
}
void use_system_fonts(bool enabled) { discover = enabled; }
FontCatalog& font_catalog() { static FontCatalog catalog(discover); return catalog; }
} // namespace typelior
