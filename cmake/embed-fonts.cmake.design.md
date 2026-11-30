# Build-time preview resources

Read resources/fonts/manifest.json, verify each unmodified font SHA256, convert
bytes into generated C++ arrays and define preview_fonts. CMAKE_CONFIGURE_DEPENDS
reconfigures if font input/manifest changes; file(CONFIGURE) avoids rewriting an
identical generated translation unit. Generated files live only in the build tree.
The generated source includes fonts.h, caches owning FontFaces and returns shared immutable bindings.
No Python, network, installed fonts or platform resource compiler is required.
CMakeLists adds the source only for TYPELIOR_PAGED_PREVIEW. The legacy diagnostic
preview remains available without the renderer/font plan. Copies of upstream
LICENSE and AUTHORS must accompany distribution of the embedded fonts.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Three-family compiled catalog

The generator now verifies and embeds Regular/Bold/Italic/BoldItalic for Liberation
Serif, Sans and Mono 2.1.5, in that order. Exact TTF hashes come from manifest.json;
all twelve files are checked-in, unmodified upstream OFL assets. Normal builds do
not inspect installed OS fonts or download files. Family/style FontBinding names
match the Home controls and preset definitions. A static const catalog constructs
FontFace owned bytes once; returned vectors share those immutable face allocations.
The first four Serif bindings retain prior ordering. Changes to font bytes/manifest
reconfigure the generated source. Typography still uses the actual supplied faces,
not native UI font substitution or synthetic bold/italic.
