# Executable DOCX qualification build

Standalone CMake project for the engine's optional DOCX component. It uses an
installed `turjan-docengine` 0.20 package with the `docx` component, or an explicit
TYPELIOR_DOCX_ENGINE_SOURCE checkout; no dependency is downloaded.

It builds `typelior-docx-io` and registers: native roundtrip, independent ZIP/XML
contracts, deterministic damaged-XML mutations and, only when TYPELIOR_DOCX_CORPUS_DIR
names a pre-fetched cache, the pinned external fixtures. Python 3.10 is required.
The mutation test has a 240-second limit because it starts several hundred
processes; the others are bounded at 30-40 seconds. Optional Word reference capture
and Word-saved verification are manual commands, not CTest entries.

## D2 correctness increment

Installed DOCX tests now require SDK 0.20.2. The independent package campaign includes retained narrow/equal/nested grids and explicit/missing/automatic/invalid theme fallback cases.

SDK minimum is 0.20.3 for explicit modern compatibility output and legacy-percentage reports. Headless docx discovery still requires no renderer or FLTK.
