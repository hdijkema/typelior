# Installed basic-layout qualification

The standalone project requests only the installed layout component, with normal
explicit dependency prefixes. A hash-pinned source font and generated Latin-only
font pair are required inputs. No implicit font/dependency download or Word launch
occurs. paragraphs.cpp tests the public layout/geometry API without any GUI.

An explicit TYPELIOR_FRIBIDI_SOURCE adds upstream BidiTest/BidiCharacterTest sources
and bundled Unicode 18 fixtures against the installed static SDK. Optional CAIRO_ROOT
adds the canonical image/PDF producer with FreeType and the previously qualified
static Cairo/pixman/zlib archives. Optional verifier Python adds independent output
inspection; CTest fixtures enforce producer-before-verifier and bounded timeouts.
Only that optional output proof uses drawing/PDF dependencies. Core/paragraph
consumers can configure without them. Current qualification is Windows/MSVC Release.

When CAIRO_ROOT is supplied, request the installed writer renderer component
rather than defining a local Cairo archive target. The producer links only that
public renderer API. This keeps static dependencies/export discovery under test
and removes a duplicate test-only backend while preserving independent PDF checks.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Table geometry and independent output

When the renderer is enabled, typelior-table-layout produces a synthetic multi-page
table PDF, per-page direct RGB and geometry.json under build/layout/tables. A separate
typelior-table-pdf-independent CTest uses the explicit verifier Python, Pillow,
pypdf and Poppler. The table_pdf fixture orders production before verification.
The full layout suite now contains seven tests; no Word session is required.

## Character-format SDK boundary

The engine API is now 0.2.0 because Paragraph/TextEditor native layouts gained
character spans and view-local typing state. Consumers explicitly request 0.2,
preventing an old SDK from being selected under the same minor version. Rebuild
all static consumers. Core remains independent of GUI/shaping/renderer discovery;
no new dependency, normal-build download or persistent schema is introduced.

## Mixed-character output fixture

The renderer-enabled configuration verifies all twelve local font hashes, then
adds character-layout and optional independent-PDF tests. The native output target
links only renderer/core APIs; the independent checker uses the explicitly selected
test Python. CTest fixture ordering creates actual artifacts before inspection.
There are now nine tests in the qualified full layout configuration. No network
or new normal-build/runtime dependency is introduced.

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

## Style-pane and raster qualification (2026-12-02)

The output proof now requires renderer SDK 0.5.1 for TextAntialias. Core layout-only discovery remains independent of rendering and GUI packages.

## Book character typography (2026-12-02)

Renderer discovery now requires SDK 0.6. Add typelior-book-typography and an optional independent PDF fixture verifier using the existing pinned font and explicit output folder. CTest orders generated PDF before Poppler/Pillow/pypdf checks; no normal-build network access is added.

## Paragraph/architecture increment (2026-12-02)

SDK 0.7 renderer discovery adds real-font line-spacing output plus a dependent independent PDF verifier. Existing pinned-font/hash and explicit-path requirements remain.

## Paragraph pagination (2026-12-03)

Use installed SDK 0.8; add the production-layout pagination fixture and its PDF artifacts alongside existing paragraph/line-spacing/character/table suites.

The optional PDF-verification Python also runs an offline Word-pagination
baseline check after the pagination PDF fixture. No Word/COM/Office process is
started by CTest or needed by ordinary builds.

## Preferred table widths (2026-12-04)

Table layout fixtures consume rebuilt SDK 0.9 for preferred widths and the pure
structural minima query. Existing independent PDF verification also checks unequal
outer/nested border positions; optional Python/Poppler inputs remain explicit.

## Structural tables (2026-12-04)

Require installed Turjan SDK 0.10 so the appended Table value layout matches the table geometry fixtures. Optional layout/render discovery remains separate from core-only model tests.

## B.1 spanning cells (2026-12-04)

Require SDK 0.11 and add an offline Word table-span baseline check to the existing table-PDF fixture group. Native Word is not a CTest dependency; actual capture is optional and separately bounded.

## B.2 (2026-12-04)

Require engine 0.11.1. Table PDF fixtures exercise split/join output and exact geometry Undo; independent verification retains existing dependencies.

Register typelior-table-topology-word-baseline behind the existing verification Python option and table_pdf fixture. It reads the pinned actual Word baseline offline and current engine topology/PDF output; no installed Word is needed for routine tests.

## Vertical cell alignment (2026-12-04)

Require SDK 0.12 for the expanded cell layout contract. Tests use synthetic documents and independent PDF extraction.

## Row heights (2026-12-04)

SDK 0.13 row-height geometry and independent PDF proof are fixture-linked bounded CTests. Existing font hashes/Word baseline tests remain unchanged.

## Table sections 1.2/1.3: sizing and cell geometry

Require SDK 0.14 for logical row geometry/advanced sizing proof.


## Sizing/appearance qualification

A dedicated bounded 1024-cell performance target records real timing CSV under an explicit artifact directory; timeout 60 seconds. The layout/PDF suite now has 21 tests.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Adds header layout plus independent PDF/raster checks with a fixture dependency; renderer/font/artifacts are explicit.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Require matching SDK 0.17 / writer 0.1.11 for changed table properties; existing test ownership stays with Typelior.

## Row continuation build contract

Require rebuilt SDK 0.18.0 / writer 0.1.12 wherever these installed components are
consumed. Layout adds synthetic row-fragment and independent PDF/raster fixtures;
viewport adds a serial two-view native input test. Existing fixture ownership and
optional dependency separation remain unchanged.

## Cell paragraph links

Require SDK 0.18.1 for cell-link behavior. Add a headless fixed-metric cell keep fixture and a dependent independent PDF extraction check; no new dependency is introduced.

## Nested continuation increment (2026-12-06)

SDK 0.18.2 adds nested-flow layout and independent PDF/raster tests. A fixture dependency ensures artifacts are generated before verification.

## Connected span increment (2026-12-06)

Adds span-flow layout plus fixture-dependent independent PDF/raster checks; SDK requirement is 0.18.3.

## Fragment alignment increment (2026-12-06)

Adds aligned-cell natural geometry and independent PDF/raster/Word-observation checks, with explicit fixture ordering and SDK 0.18.4.

## Tall-row and property increment (2026-12-06)

SDK 0.18.5 adds tall span-row source/geometry and fixture-dependent independent PDF tests, plus a model-only shared-grid cell width target. Explicit artifact/font paths and bounded timeouts remain.

## Cell options/default margins increment (2026-12-07)

SDK is 0.19.0 and writer is 0.1.14; all static consumers rebuild. Cells support
wrap/fit/inherit-margins policy, tables hold live default margins. Native Options
and Default cell margins subdialogs edit private outer drafts; only outer OK
performs full canonical validation/layout and one expected-revision edit.
Tristate mixed preserves each original owner. Explicit side edits opt out of
inheritance; clearing fields preserves existing values. Inherited margin fields
refresh from the private table draft and are disabled until opting out.
No new widget or application CSS is introduced. Dutch chrome uses existing tr().

Conditional checkpoint v21 stores complete keyed default-margin/option records
with duplicate/unknown/missing/flag validation. Old versions infer inheritance
for default padding and explicit ownership for custom padding. v21 is selected
only when new semantics cannot be represented in the prior profiles. Legacy
v1-v20 byte regressions remain required. Source geometry/inline_scale is not stored.

Host cases cover inherited/explicit/nested policy, source/hit/fit geometry, native
nested-draft Cancel/single Undo and v21 SQLite reopen/malformed booleans. Native
fitting/strict no-wrap are not exact Word spacing/autofit certification; see writer
ADR 088 and QUALITY.md for exact evidence and remaining limits.

## Word policy / architecture report increment (2026-12-07)

Adds native counterparts and fixture-ordered offline Word policy comparison. The latter runs without Word and explicitly records fixed-width noWrap as a known difference. SDK is 0.19.1.

Renderer-dependent option/reference targets are gated by CAIRO_ROOT, like the
older output fixtures. A fresh layout-only configure/build/test without requesting
the renderer passes paragraph/core-width cases. The full Cairo profile retains
42 registered cases; the optional guard must not make headless discovery fail.

SDK minimum is 0.19.2. Recursive nested-row layout/PDF/Word-observation checks are renderer-gated; the native nested-row campaign is serial and consumes installed writer 0.1.14. No new dependency or application ABI is introduced.

SDK minimum is now 0.20.3. The Cairo integration profile also discovers docx for the percent-width producer; pure layout discovery remains renderer/docx-free. The native producer is a fixture prerequisite for the optional offline Word/PDF verifier.

## Consistent outline SDK consumers

The public style-value extension requires engine 0.21.0 and writer 0.2.0. All static source/installed consumers must rebuild together. The host also requires fontchooser 0.2.1 for reliable native mouse acceptance. Normal configuration remains offline. Native test builds additionally provide typelior-docx-render using existing codec/font/layout/render modules; it does not add a production document engine.

## Mixed selection SDK boundary

Engine 0.22 adds canonical mixed-block selection commands and ordered paragraph
insertion. Writer 0.3 routes document selection/geometry to that authority. All
static consumers rebuild together; recovery/DOCX wire formats are unchanged.
The host adds core-only block-selection contracts and a serial native Ctrl+A/
physical-drag regression without private document fixtures.

## Resolved rotated peer-frame regression

The renderer/DOCX profile requires SDK 0.22.1 and adds the pinned seven-case
production DOCX/native PDF producer. Optional Python runs an offline retained Word
column-break oracle after its fixture prerequisite. Normal pure-layout consumers
remain renderer/DOCX-free; ordinary builds never start Word or download files.

Installed layout/renderer discovery now requires SDK 0.22.2. The rotated-frame
producer receives the owned compact auto-row source fixture as an explicit path;
its existing offline Word verifier also checks the compact source hash/columns.

## Signed-indent layout baseline (2026-12-08)

Installed layout consumers require Turjan 0.22.3. Existing raster/PDF and offline Word controls remain independent of native widgets; the paragraph producer includes an outdent origin/hit regression.

## Contextual spacing SDK baseline (2026-12-09)

Installed consumers require engine 0.23.0 and, where used, rebuilt writer 0.5.0. The enlarged public layout aggregate must match all static object code. The headless layout suite additionally qualifies actual contextual spacing through contextual.cpp.


## Hyperlink ABI baseline (2026-12-09)

Installed consumers require engine 0.24 and rebuilt writer 0.6 where used. Source mode uses matching sibling targets. New model/input executables qualify semantic link ranges and native host callback routing. No dependency download or application database enters these consumers.


## Numbering SDK baseline

Engine 0.25/writer 0.7 require rebuilt document/layout aggregate consumers. New host model/native/installed layout tests cover single-level lists. Existing source/installed dependency boundaries remain unchanged.


## Ligature SDK baseline

Engine 0.26/writer 0.8 require rebuilt character/shaping aggregates. Host model/native and installed layout/DOCX consumers qualify explicit OpenType policy. The optional layout verification Python additionally supplies FontTools for a renamed generated GSUB test fixture; normal builds never download dependencies.

## Endnote ownership increment (2026-12-09)

SDK 0.27 / writer 0.9 append distinct endnote object/story roles while retaining
all historical enum values. Existing collapsed-bookmark ownership, text editing,
structure deletion, live ranges and Undo remain authoritative. Validation requires
a matching note role and forbids floating placement. Typelior selects checkpoint
v27 only for endnotes, widening enum admission only at that version; v1-v26 bytes
and note-free documents keep their previous profile. DOCX, numbering, layout and
native note navigation remain explicit later gates; no file admission is added.
See ADR 103 and the synthetic typelior-endnote-model regression.

## SDK 0.28 / writer 0.10 baseline

The enlarged AnchoredObject carries managed inline note ownership. Require rebuilt
matching static packages. The host model suite adds typelior-note-reference-model,
covering ordinary and mixed/table selection, Unicode tailoring, history, immutable
readers and conditional v28 recovery. No runtime library/download/widget is added.


The always-available typelior-note-reference-boundary target links installed layout/
core only and uses the pinned font. It qualifies the new public API/aggregate and
keeps unsupported note layout as a negative control between successful ordinary
layout controls. No Cairo or additional dependency is required for this probe.

## Note policy/appearance increment (2026-12-09)

Installed layout and optional renderer/DOCX discovery require SDK 0.29. The
note-reference-boundary target also consumes installed notes.h/settings, while
retaining positive ordinary-layout controls and negative physical note admission.

## Managed endnote profile (2026-12-10)

Installed SDK 0.30 tests add endnotes.cpp for source glyph/story/page contracts and a Poppler/pypdf fixture-dependent verification of its PDF/raster artifacts. Existing body/table/font/layout gates remain active.

## Managed footnote profile (2026-12-10)

Installed discovery requires SDK 0.31. footnotes.cpp adds reservation/continuation,
keeps, source/Undo, placement and table-reference probes; its fixture-dependent PDF
check reuses verify-endnotes.py --footnotes. No new library or live Word is required.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Requires SDK 0.32. Existing endnote layout consumer now reopens its exported DOCX and requires stable pagination; all other source/font/table/PDF gates remain active.


## Header/image integration

The installed header-image consumer links renderer/docx plus the host recovery codec, uses the pinned font and isolated output, and qualifies atomic image edits, v31, repeated header geometry, aligned tabs and two DOCX cycles.


SDK 0.34 is the required installed model/geometry ABI for this compatibility package. Native consumers additionally require writer 0.16. Source fixtures and generated outputs remain isolated beneath the supplied build tree.


## Book compatibility increment (Windows profile qualified)

The installed layout/renderer consumer requires SDK 0.35; existing Word table and paragraph baselines remain regression checks.


## Structured-report compatibility (implementation in qualification)

Require the rebuilt SDK 0.36 ABI; existing installed Word geometry baselines remain regressions.

## Equal-width column delivery

SDK 0.37 / writer 0.19 require rebuilt consumers for authored column metadata and retained input geometry. Column conversion/layout modules remain in the headless engine; independent synthetic model/native/OPC tests remain in Typelior. Normal configuration adds no downloads or dependencies.

SDK 0.37.1 / writer 0.19.1 pin the Word-reference column-flow correction; rebuilt source and installed consumers must use the corrected paginator.


## Scientific SDK consumer pin

Installed tests now require SDK 0.38.0 (and the corresponding writer where used), so the formula/image/font-policy ABI cannot be mixed with historical static binaries.


## Margin-frame consumer pin

Installed consumers require SDK 0.39.0 / matching writer for the extended frame/document policy ABI. Synthetic margin packages and owned native input extend the application/DOCX checks; no private file becomes a CTest input.


## SDK 0.40 / writer 0.22

Matching static rebuilds are required for new paragraph fill/spacing and derived publication/measurement data. Engine core owns document_index; layout owns paragraph_cache. Host CTest adds independent repeated-image/paragraph fixtures, cold-versus-cached phase measurement and serial owned native event-to-flush checks. Installed consumers require the same SDK generation; normal configuration adds no downloads.


## Immediate input ABI (SDK 0.41 / writer 0.23)

Matching static consumer rebuilds are required for shared registry/page storage
and private derived flow checkpoints. The installed engine includes shared_vector.h;
local paragraph patching and flow checkpoints remain private implementation modules.
The host adds cold-versus-incremental inline-flow qualification and a test-only
actual-application typing probe with explicit isolated recovery. No new dependency
or normal-build download is introduced.

The installed layout consumer requires SDK 0.42. The full optional DOCX profile adds the synthetic floating-tables source/layout/DOCX/recovery executable, with an explicit pinned font and no private source files.
