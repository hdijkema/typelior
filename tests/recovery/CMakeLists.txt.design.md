# Independent host recovery test build

Consume installed writer core unless the parent already provides that target.
Reuse Recovery.cmake for the exact SQLite/codec implementation. Build one synthetic
recovery executable with explicit build artifact directory and a finite timeout.
The parent application includes the same scenario; standalone configuration proves
that the storage adapter does not need FLTK/layout/Cairo or source-tree aliases.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

Optional explicit pre-extraction SQLite/payload fixture paths add a separate
byte-preservation regression. No existing production file is inferred or loaded.

The immutable pre-extraction fixture is now bundled as synthetic test data and
enabled by default. SHA256 values from its manifest are checked during configure;
explicit paths remain overrideable. The distributed SQLite backup uses DELETE
journal mode so read-only tests do not create source-tree WAL/SHM sidecars.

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

Standalone recovery discovery now requires SDK 0.9.0 because the width fixtures
read the appended Table values and call the new setter. Existing root core targets
are reused; no GUI/shaping dependency is added to recovery tests.

## Structural tables (2026-12-04)

Require SDK 0.10 to rebuild recovery/checkpoint tests against appended Table properties; SQLite remains a host test dependency, never an engine dependency.

## B.1 spanning cells (2026-12-04)

Recovery tests rebuild against SDK 0.11 canonical table layouts and the conditional v12 codec.

## B.2 (2026-12-04)

Require engine 0.11.1 for split/join recovery fixtures; historical pre-extraction profile/hash gates remain unchanged.

## Vertical cell alignment (2026-12-04)

Require SDK 0.12 for Story alignment in conditional v13 checkpoints and SQLite reopening.

## Row heights (2026-12-04)

Require SDK 0.13 for the public Table layout and v14 row metadata.

## Table sections 1.2/1.3: sizing and cell geometry

Require SDK 0.14 for v15 model fields.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Requires SDK 0.16 for canonical header count decoding and reopening.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Require matching SDK 0.17 / writer 0.1.11 for changed table properties; existing test ownership stays with Typelior.

## Row continuation build contract

Require rebuilt SDK 0.18.0 / writer 0.1.12 wherever these installed components are
consumed. Layout adds synthetic row-fragment and independent PDF/raster fixtures;
viewport adds a serial two-view native input test. Existing fixture ownership and
optional dependency separation remain unchanged.

## Placement/corpus increment (2026-12-07)

SDK 0.19.3 is required because the recovery fixture now calls set_object_placement. Existing historical byte-profile checks and SQLite schema remain unchanged.

The standalone recovery consumer now requires SDK 0.42 for conditional v39 table placement. Parent builds reuse the existing matching core target; no dependency download or source fallback is added.
