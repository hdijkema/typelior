# Build-time preview resources

Read resources/fonts/manifest.json, verify each unmodified font SHA256, convert
bytes into generated C++ arrays and define preview_fonts. CMAKE_CONFIGURE_DEPENDS
reconfigures if font input/manifest changes; file(CONFIGURE) avoids rewriting an
identical generated translation unit. Generated files live only in the build tree.
The generated source includes fonts.h and returns independently owning FontFaces.
No Python, network, installed fonts or platform resource compiler is required.
CMakeLists adds the source only for TYPELIOR_PAGED_PREVIEW. The legacy diagnostic
preview remains available without the renderer/font plan. Copies of upstream
LICENSE and AUTHORS must accompany distribution of the embedded fonts.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.
