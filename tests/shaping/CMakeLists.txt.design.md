# Installed shaping package qualification

This independent headless CMake project requests fltk-writer COMPONENTS shaping.
It links only the public exported target, so missing transitive HB/core/Unicode
requirements fail normally rather than being masked by source-tree include paths.
It never discovers FLTK or Cairo and does not download fonts/dependencies.

The explicit font path and SHA256 must match at configure time. A missing/wrong
font fails instead of silently skipping geometry checks. The executable receives
that file as an argument; the CTest has a 20-second timeout. Windows/MSVC is the
current qualified toolchain; portability remains a separate release task.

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

## Structural tables (2026-12-04)

Installed engine minimum is SDK 0.10 so reused canonical Table/TextEditor layouts cannot mix with earlier static headers. Shaping fixtures themselves retain their existing contract.

## B.1 spanning cells (2026-12-04)

Require SDK 0.11 headers/archive so canonical Table/address values are not mixed with older packages; shaping behavior itself is unchanged.

## B.2 (2026-12-04)

Requalify installed engine 0.11.1 without changing the existing typography fixtures.

## Vertical cell alignment (2026-12-04)

Require coherent SDK 0.12 headers/archives after the Story ABI change; shaping behavior itself is unchanged.

## Row heights (2026-12-04)

Require coherent SDK 0.13 after public value-layout changes; shaping itself is unchanged.

## Table sections 1.2/1.3: sizing and cell geometry

Require coherent SDK 0.14, with no shaping algorithm change.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Uses SDK 0.16 package consistently with other current host consumers.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Require matching SDK 0.17 / writer 0.1.11 for changed table properties; existing test ownership stays with Typelior.

## Row continuation build contract

Require rebuilt SDK 0.18.0 / writer 0.1.12 wherever these installed components are
consumed. Layout adds synthetic row-fragment and independent PDF/raster fixtures;
viewport adds a serial two-view native input test. Existing fixture ownership and
optional dependency separation remain unchanged.
