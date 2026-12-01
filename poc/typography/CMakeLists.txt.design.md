# Independent typography probe build

This opt-in CMake project consumes installed fltk-writer::core, HarfBuzz 15.2 and
FreeType 2.15 packages. It does not request writer's view component or FLTK, nor
add these libraries to the ordinary Typelior application. Native shaping experiments
live here; the selected production integration will belong to writer's core.

The font path and SHA256 must be explicit. Configuration checks the bytes against
that identity before registering the headless CTest. Missing/substituted fonts fail
configuration rather than producing incomparable metrics. Source does not bundle a
font, download anything, change installed fonts or require Word/system font lookup.

The executable links only installed public APIs. Windows/MSVC static Release is the
first tested configuration; this is not an all-platform or full-toolchain claim.
main.cpp.design.md describes the actual shaping and raster contracts and their limits.

The pinned HarfBuzz CMake installation does not provide a version-config file;
find_package therefore omits a version argument and the executable rejects runtime
versions other than the exact HB/FT pins. Passing CMAKE_INSTALL_INCLUDEDIR=include
when building HB avoids its first-configure GNUInstallDirs ordering problem, which
otherwise exports /harfbuzz as the include path. No upstream source is modified.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Character-format SDK boundary

The engine API is now 0.2.0 because Paragraph/TextEditor native layouts gained
character spans and view-local typing state. Consumers explicitly request 0.2,
preventing an old SDK from being selected under the same minor version. Rebuild
all static consumers. Core remains independent of GUI/shaping/renderer discovery;
no new dependency, normal-build download or persistent schema is introduced.

## Style definition SDK boundary

Managed styles change native document/paragraph layout. Consumers require Turjan SDK 0.3 and rebuild statically. Normal configuration remains offline. Typelior owns the new core-only style feature contract; source/installed consumers use the same authority.

## Font-resource SDK update

Static engine consumers now require turjan-docengine 0.3.1 for immutable font
resource replacement/variation inputs. Rebuild consumers consistently; no normal
configuration download or authored/persistent format change is introduced.

## Synthesis resource SDK

Require SDK 0.3.2 for immutable FontSynthesis inputs and rebuild static consumers.
Existing dependency/component discovery stays unchanged; no file format or
normal-build network/download dependency is added.

## SDK 0.4 integration

Appended engine character/shaping/layout/palette structures require consistently
rebuilt 0.4 consumers. Explicit package requirements reject older 0.3 archives.
Typelior's local CSS target includes the flat-scheme source; its installed ribbon
path requires compact-profile 0.3. Normal dependency discovery remains offline.

## Font tab and effect delivery (2026-12-01)

Require rebuilt Turjan SDK 0.5 for appended public character/shaping structures.
Core-only discovery remains independent of GUI, shaping and rendering dependencies; the
optional component requirements of this consumer remain explicit. Normal builds stay
offline.
