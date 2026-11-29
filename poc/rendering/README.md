# Positioned image/PDF qualification probe

The independent headless experiment now passes **2/2** on Windows/MSVC Release:
one producer test and one independent PDF/geometry verifier. It uses installed
writer::core (Unicode 18), HarfBuzz 15.2.0, FreeType 2.15.0 and Cairo 1.18.6.
The ordinary Typelior application does not link Cairo yet. This proves a bounded
backend path, not an automatic paginator or general Word layout compatibility.

## Actual evidence

- Two physical pages use the document's authored 11906 x 16838 twips, converted to
  595.3 x 841.9 points. Both PDF and direct raster consume one positioned glyph list.
- PDF contains embedded TrueType subsets and ToUnicode mappings, independently
  inspected with pypdf and Poppler. Combining scalar text is retained unchanged.
- RTL glyphs use logical cluster association and the BACKWARD flag. Characters and
  visual ordering survive; Poppler inserts layout spaces/bidi markers, so exact RTL
  copy/paste behavior is not yet fully qualified.
- Per-line ink bounds agree within two pixels at 150 dpi. The four synthetic image
  colors match exactly in the direct bitmap and independent PDF render.
- PAGE/NUMPAGES use the real engine field evaluator with explicitly supplied
  occurrences. Two pages are positioned by the fixture, not computed by a paginator.
- Both PDF pages and the direct raster were visually inspected. Output is not
  tagged/accessibility-qualified, and no full complex-script/fallback claim is made.

Artifacts are under build/rendering/artifacts: reference.pdf, page-1.png,
page-2.png, direct.png and verification.json. They are synthetic build products.
The [source manifest](source-manifest.json) pins audited source files and tools.

## Dependency provisioning

Cairo archive SHA256 is
`1c767308174337a74694da0f3ec069c271452163a1ef4540964c50c301f157d4`, checked against
the publisher's checksum. Setup uses isolated Python build tools (Meson 1.12.1,
Ninja 1.13.2 and pkgconf 3.0.7.post0), the existing MSVC environment and installed
FreeType. Explicit provisioning resolves the upstream-pinned pixman 0.44.2/zlib
1.3.1 wraps with their source/patch hashes. Normal app/probe configuration does not
download anything. Archive those setup inputs for a future offline build.

Apply [the local Windows repair](cairo-win32-no-dwrite.patch) to the Cairo 1.18.6
source before building. It fixes the disabled-DWrite/Vista-target combination;
see its adjacent design for exact scope. No fork or upstream publication was made.

```powershell
$env:PATH = 'C:/devel/dependencies/build-tools/Scripts;' + $env:PATH
$env:PKG_CONFIG_PATH = 'C:/devel/dependencies/freetype-2.15.0/install/lib/pkgconfig'
meson setup C:/devel/dependencies/cairo-1.18.6/build C:/devel/dependencies/cairo-1.18.6 --vsenv --default-library=static --buildtype=release --prefix=C:/devel/dependencies/cairo-1.18.6/sdk -Dauto_features=disabled -Dfreetype=enabled -Dzlib=enabled -Dtests=disabled -Dpng=disabled -Dfontconfig=disabled -Ddwrite=disabled
meson compile -C C:/devel/dependencies/cairo-1.18.6/build -j 4
meson install -C C:/devel/dependencies/cairo-1.18.6/build --no-rebuild
```

On case-insensitive Windows, the source archive's INSTALL file conflicts with an
install directory of that name: the SDK prefix is deliberately **sdk**, not install.
After changing a Meson prefix, regenerate with compile before --no-rebuild install.
Upstream also builds Win32, script and PS paths under these options; the probe links
only the Cairo archive plus its static dependencies, not the script interpreter.

## Probe build and verification

From Typelior's root:

```powershell
cmake -S poc/rendering -B build/rendering -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:/devel/zc5/FLTK/fltk-writer/build/install-core;C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/harfbuzz-15.2.0/install;C:/devel/dependencies/freetype-2.15.0/install" `
  -DCAIRO_ROOT=C:/devel/dependencies/cairo-1.18.6/sdk `
  -DTYPELIOR_PROBE_FONT=C:/Windows/Fonts/LiberationSerif-Regular.ttf `
  -DTYPELIOR_PROBE_FONT_SHA256=058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74 `
  -DTYPELIOR_PDF_VERIFY_PYTHON=C:/devel/dependencies/build-tools/Scripts/python.exe
cmake --build build/rendering --config Release
ctest --test-dir build/rendering -C Release --output-on-failure
```

The optional verifier needs Pillow, pypdf and Poppler tools on PATH. It never
starts Word. Cairo uses its LGPL 2.1 alternative; main notices plus pixman/zlib
notices are retained in LICENSES/rendering. Full packaging/relinking/font license
inventory and all-open-source toolchain/platform qualification remain release work.

The production adapter must expose renderer-neutral glyph geometry rather than
export these probe-specific Cairo structs into the document model.
