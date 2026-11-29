# Headless typography dependency experiment

This independent project is the phase 2 source/build proof for HarfBuzz and
FreeType. It lives in Typelior, the integration/research host. The engine and its
future production shaping adapter remain in fltk-writer. The ordinary app's build
does not discover or link these dependencies yet.

## Pins and source inspection

- HarfBuzz 15.2.0: `ed51d202cfd0c29372d3ee056eb0dc715688a410`.
- FreeType 2.15.0: `37515cf56ba3349656049edbed89ffc6f6466f2d`.
- Exact inspected file hashes: [source-manifest.json](source-manifest.json).
- The explicit installed test font is LiberationSerif-Regular.ttf, SHA256
  `058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74`.
  Its bytes are not bundled or silently substituted. Bring that exact file for
  this particular fixture; other fonts require separate expected observations.

The source audit traced hb_shape_full through shape-plan execution and the native
OpenType font functions through cmap and horizontal-advance access. It also checked
FreeType's face creation, glyph loading and rendering entry points, build dependency
switches and licenses. This is source evidence, not only README claims.

## Standalone dependency builds

Unmodified clones live outside application repos at C:/devel/dependencies.
Build/install each with CMake, static Release. FreeType's external zlib, bzip2, PNG,
HarfBuzz, Brotli and Apple HVF dependencies are explicitly disabled. HarfBuzz builds
the core only: subset, raster, vector, GPU, utils, FreeType, GLib and ICU options
are off; Cairo/Graphite/platform shapers remain off. No downloads happen in a normal
consumer build. See [build commands](build.md) for the exact configuration.

HarfBuzz's CMake file warns that upstream's primary build system is Meson and its
CMake support is community-maintained. The experiment uses the existing CMake/MSVC
toolchain; a Meson/open-toolchain and multi-platform release proof remains required.

## Probe build

Run from Typelior's root with installed dependency prefixes:

```powershell
cmake -S poc/typography -B build/typography -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_PREFIX_PATH=C:/devel/zc5/FLTK/fltk-writer/build/install-core;C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/harfbuzz-15.2.0/install;C:/devel/dependencies/freetype-2.15.0/install" `
  -DTYPELIOR_PROBE_FONT=C:/Windows/Fonts/LiberationSerif-Regular.ttf `
  -DTYPELIOR_PROBE_FONT_SHA256=058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74
cmake --build build/typography --config Release
ctest --test-dir build/typography -C Release --output-on-failure
```

The probe verifies nominal metrics, kerning, combining attachment, an explicitly
directed Hebrew run, missing glyph detection and independence of shaping advances
from FreeType raster size. It does not provide paragraph bidi, script itemization,
fallback, line breaking, pagination, PDF export, Word equivalence or performance
qualification. Source designs explain ownership, units and actual call chains.

## Rendering/PDF observation

The current HarfBuzz release has optional raster/vector/GPU libraries, so they
should be considered before adding a larger rendering stack. But the inspected
hb-vector PDF path converts glyph outlines/color paint into a single-page vector
document. The inspected output builders do not supply selectable text/font
embedding/ToUnicode machinery. That is insufficient evidence for our required
word-processor PDF export; an outline-only PDF is not a substitute. These modules
were left disabled and have not been built or qualified by this experiment.

The subsequent [rendering probe](../rendering/README.md) now qualifies Cairo's
positioned-glyph/embedded-font path with independent checks (ADR-026). Its evidence
is separate from this shaping-only probe; production integration is still pending.

## Licensing and limits

HarfBuzz's Old MIT notice and FreeType's license choice/FTL text are retained under
LICENSES/typography. The FTL path is selected for this experiment; credit the
FreeType Project, copyright 1996-2026. The release inventory must also cover the
specific module notices described in FreeType's root LICENSE.TXT and all bundled
or externally supplied fonts. The test font itself is not redistributed.

This is an optional local source/build experiment, not a complete binary release
or a claim that an entire text-layout stack has passed qualification.

Unicode data is now aligned: HarfBuzz 15.2.0 and utf8proc 2.12.0 use Unicode 18.
Writer's runtime data-version assertion and upstream Unicode 18 conformance suite
pass (ADR-025). The earlier mismatch was resolved by upgrading the existing small
dependency. This alignment alone does not prove complete latest-script support.

Build issues discovered by the installed consumer: HarfBuzz's CMake path lacks a
package-version file, so the probe checks exact HB/FT runtime versions instead of
passing an unsupported find_package version argument. Its CMake file expands the
install include directory before including GNUInstallDirs; an initial configuration
without a cached directory exported /harfbuzz. Explicit CMAKE_INSTALL_INCLUDEDIR=include
fixes that reproducibly without modifying upstream source. See the recorded setup.
These issues reinforce the Meson release-build gate; they are not engine failures.

## Observed Windows result (2026-11-28)

Both static libraries built/installed and the independent headless CTest passes
1/1. The font reports Liberation Serif Version 2.1.5, UPEM 2048; AV is 2694 design
units = 289.39453125 twips at 11 pt. The combining sequence yields one attached
glyph; Hebrew RTL byte clusters are 6,4,2,0; missing glyph is exposed. Unhinted A
rasterizes at 16/32 pixels while shaping advance stays unchanged. Malformed UTF-8
is rejected before shaping. See [results.json](results.json) for scope and sizes.

A separate negative configuration test with an incorrect font SHA256 was rejected
with the intended diagnostic. PE import inspection lists only Windows/UCRT/MSVC
runtime imports, without FLTK or dynamic HB/FT library dependencies. This does not
measure peak memory or prove an all-open-source toolchain/runtime distribution.
The Release probe executable is 2,133,504 bytes, excluding font and runtime; archive
sizes in results.json are not the shipped executable footprint. Source inventory
counts include disabled modules/generated tables and are not compiled-runtime LOC.

The probe was rebuilt and passes 1/1 against the Unicode 18 core SDK. Artifact
byte sizes in results.json describe the original recorded build, not a universal
reproducible size or a whole-product footprint.
