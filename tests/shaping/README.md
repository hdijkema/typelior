# Installed headless shaping adapter scenarios

This is a public-package test of the new optional fltk-writer::shaping adapter,
distinct from the earlier direct upstream HB/FT research probe. It passes 1/1 on
Windows/MSVC Release with the existing hash-pinned Liberation Serif font.

From fltk-writer's root, build a headless SDK with the additional component:

```powershell
cmake -S . -B build/shaping -DFLTK_WRITER_BUILD_VIEW=OFF -DFLTK_WRITER_BUILD_SHAPING=ON -Dharfbuzz_DIR=C:/devel/dependencies/harfbuzz-15.2.0/install/lib/cmake/harfbuzz
cmake --build build/shaping --config Release
cmake --install build/shaping --config Release --prefix C:/devel/zc5/FLTK/fltk-writer/build/install-shaping
```

From Typelior's root:

```powershell
cmake -S tests/shaping -B build/shaping -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:/devel/zc5/FLTK/fltk-writer/build/install-shaping;C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/harfbuzz-15.2.0/install" `
  -DTYPELIOR_SHAPING_FONT=C:/Windows/Fonts/LiberationSerif-Regular.ttf `
  -DTYPELIOR_SHAPING_FONT_SHA256=058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74
cmake --build build/shaping --config Release
ctest --test-dir build/shaping -C Release --output-on-failure
```

There is no FLTK/display/FreeType/Cairo/Word requirement. The explicit font is not
redistributed or silently substituted. Tests cover owned bytes, physical kerning,
combining preservation, RTL logical clusters, missing coverage and worker isolation.
The adapter consumes directed runs; paragraph bidi/itemization/fallback, actual
line/page layout and caret geometry remain open in 3.1. See adjacent designs.
