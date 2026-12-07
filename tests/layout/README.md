# Installed basic layout qualification

Windows/MSVC Release passes **5/5**: basic paragraph scenarios, upstream Unicode 18
BidiTest/BidiCharacterTest, canonical image/PDF producer and independent PDF verifier.
The four-page fixture yields **55/55/51/1 lines**, also extracted independently by
Poppler. It preserves all 80 combining sequences and uses embedded fonts/ToUnicode.
All four PDF pages were visually inspected. This is basic-profile evidence, not
Word geometry equivalence or a representative performance qualification.

## Explicit dependency setup

Pinned sources and inspected data hashes are in [source-manifest.json](source-manifest.json).
Provision outside application repositories; ordinary builds never download.

```powershell
git clone --depth 1 --branch v1.0.18 https://github.com/fribidi/fribidi.git C:/devel/dependencies/fribidi-1.0.18
git clone --depth 1 --branch libunibreak_8_0_1 https://github.com/adah1972/libunibreak.git C:/devel/dependencies/libunibreak-8.0.1
$env:PATH = 'C:/devel/dependencies/build-tools/Scripts;' + $env:PATH
meson setup C:/devel/dependencies/fribidi-1.0.18/build C:/devel/dependencies/fribidi-1.0.18 --vsenv --default-library=static --buildtype=release --prefix=C:/devel/dependencies/fribidi-1.0.18/sdk -Ddocs=false -Dbin=false -Dtests=false
meson compile -C C:/devel/dependencies/fribidi-1.0.18/build -j 4
meson install -C C:/devel/dependencies/fribidi-1.0.18/build --no-rebuild
```

The existing isolated build-tools environment contains Meson/Ninja/pkgconf; the
versions are recorded with earlier rendering setup. For libunibreak, from writer:

```powershell
cmake -S cmake/libunibreak -B C:/devel/dependencies/libunibreak-8.0.1/build -G "Visual Studio 17 2022" -A x64 -DUNIBREAK_SOURCE=C:/devel/dependencies/libunibreak-8.0.1 -DCMAKE_INSTALL_PREFIX=C:/devel/dependencies/libunibreak-8.0.1/sdk
cmake --build C:/devel/dependencies/libunibreak-8.0.1/build --config Release
ctest --test-dir C:/devel/dependencies/libunibreak-8.0.1/build -C Release --output-on-failure
cmake --install C:/devel/dependencies/libunibreak-8.0.1/build --config Release
```

The unchanged upstream library passes 6/6 (19,338 line cases plus word/grapheme/
extra/incomplete-input suites). Layout uses only its Unicode **17** line data;
core graphemes, HB and FriBidi data are **18**. The result profile records this
explicitly; see writer ADR-028/029. No unqualified Unicode 18 line upgrade is made.

## Build the optional writer layout SDK

From writer's root, using the previously qualified HB/utf8proc SDKs:

```powershell
cmake -S . -B build/layout -G "Visual Studio 17 2022" -A x64 -DFLTK_WRITER_BUILD_VIEW=OFF -DFLTK_WRITER_BUILD_LAYOUT=ON `
  "-DCMAKE_PREFIX_PATH=C:/devel/dependencies/harfbuzz-15.2.0/install;C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/libunibreak-8.0.1/sdk" `
  -DFriBidi_ROOT=C:/devel/dependencies/fribidi-1.0.18/sdk
cmake --build build/layout --config Release
cmake --install build/layout --config Release --prefix C:/devel/zc5/FLTK/fltk-writer/build/install-layout
```

## Fixtures and consumer tests

From Typelior, explicitly generate renamed ASCII-only test fonts with and without
an authored GDEF ligature caret. FontTools 4.65.0 is test provisioning only; it is
not a dependency of writer/layout or the application. The original font hash is
checked before conversion and the original is never overwritten.

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe -m pip install fonttools==4.65.0
C:/devel/dependencies/build-tools/Scripts/python.exe tests/layout/subset-font.py C:/Windows/Fonts/LiberationSerif-Regular.ttf build/layout-inputs/latin.ttf
cmake -S tests/layout -B build/layout -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:/devel/zc5/FLTK/fltk-writer/build/install-layout;C:/devel/dependencies/harfbuzz-15.2.0/install;C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/libunibreak-8.0.1/sdk;C:/devel/dependencies/freetype-2.15.0/install" `
  -DFriBidi_ROOT=C:/devel/dependencies/fribidi-1.0.18/sdk `
  -DTYPELIOR_LAYOUT_FONT=C:/Windows/Fonts/LiberationSerif-Regular.ttf `
  -DTYPELIOR_LAYOUT_FONT_SHA256=058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74 `
  -DTYPELIOR_LAYOUT_SUBSET=C:/devel/zc5/FLTK/typelior/build/layout-inputs/latin.ttf `
  -DTYPELIOR_FRIBIDI_SOURCE=C:/devel/dependencies/fribidi-1.0.18 `
  -DCAIRO_ROOT=C:/devel/dependencies/cairo-1.18.6/sdk `
  -DTYPELIOR_LAYOUT_VERIFY_PYTHON=C:/devel/dependencies/build-tools/Scripts/python.exe
cmake --build build/layout --config Release
ctest --test-dir build/layout -C Release --output-on-failure
```

Omit FriBidi source to skip optional upstream conformance executables; omit Cairo
root/verifier Python for a pure layout API consumer without FT/Cairo/PDF tooling.
The full five-test qualification above enables both. Verifier Python additionally
needs Pillow/pypdf and Poppler tools on PATH as in the earlier rendering experiment.

Artifacts are build/layout/artifacts/layout.pdf, direct.png, page-1.png through
page-4.png, bbox.html and verification.json. They come from one actual LayoutResult;
no renderer shapes or repaginates independently. Differences from Word and more
complex font/script behavior remain separate qualification campaigns.

The [basic profile contract](../../../fltk-writer/docs/LAYOUT.md) describes supported
behavior and explicit rejections. No GUI, patient records or Word session is used.

## Editable table geometry and PDF

With renderer/verifier inputs enabled the suite now has seven tests. The two added
tests produce build/layout/tables/tables.pdf, direct-N.ppm and geometry.json, then
independently render page-N.png with Poppler and check pypdf text/font embedding,
cell text bounds and thin grid visibility. The synthetic 12x2 fixture spans two
pages; table row growth/undo and unsupported oversized/nested cases are explicit.
The original four-page body proof remains a separate regression.

## Nested-row qualification (2026-12-07)

Nested oversized rows: `typelior-nested-row-fragments`, independent PDF and offline Word-baseline gates cover two/three levels, child/parent spans and a 600-line source-conservation case. Renderer-only targets stay inside CAIRO_ROOT. SDK minimum 0.19.2.

The renderer integration profile now also requests docx from SDK 0.20.3. typelior-percent-widths produces eleven native PDF/DOCX cases; typelior-percent-width-word-baseline independently checks deterministic inputs and retained Word measurements, explicitly recording the remaining border gaps.
