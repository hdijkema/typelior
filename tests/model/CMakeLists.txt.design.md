# Formatting extraction (2026-12-13)

Formatting, named-style, line-spacing and pagination workflows now link the public
fltk-writer::formatting target rather than compiling ../../src/formatting.cpp.
Standalone mode requests installed writer 0.24.1 COMPONENTS formatting; the test
project stays headless and does not discover FLTK. Other model contracts continue
to link canonical turjan::core. Historical details below describe their behavior.

# Standalone headless semantic workflow tests

This small project works either as a Typelior subdirectory, reusing its public core
target, or independently via an installed fltk-writer package COMPONENTS core. It
never requests FLTK/view or typography libraries. The bookmark/field and canonical-structure executables test real
public model operations and field evaluation without a GUI or Word installation.

Typelior enables this through TYPELIOR_MODEL_TESTS independently of its optional
native tests. Standalone setup uses ordinary CMAKE_PREFIX_PATH for writer/utf8proc.
CTest returns actual failures in Release because checks use explicit exceptions.
All content/layout contexts are synthetic; no document files or preferences are used.

The canonical structure scenario has its own CTest and 20-second timeout.

The additional typelior-text-editing target links only writer core. It qualifies
grouped text commands, grapheme boundaries, multi-paragraph replacements, stale
composition rejection and checkpoint frontier through public APIs. Standalone
configuration remains headless and independently consumes installed core.

typelior-word-deletion is a separate core-only executable/CTest with a 20-second
timeout. It qualifies exact word/selection deletion, conservative paragraph joins,
Unicode graphemes, history/caret/style/reference restoration and no-op boundaries.
Its inputs remain synthetic memory state; it introduces no GUI/font/store dependency.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Editable table contract

typelior-table-model-tests links only turjan::core. Its typelior-editable-tables
CTest runs synthetic story-local edits, structural history and invalid-context
checks with the same bounded timeout. No font, display, file or clipboard is needed.
The standalone headless suite now contains five tests.

## Image resource contract

typelior-image-model-tests adds a sixth standalone core-only CTest,
typelior-image-resources. It checks decoded RGBA ownership, alpha, history/snapshot
lifetime, deep checkpoint import and bounds without GUI, codecs, files or fonts.

## Application paragraph-formatting policy

typelior-formatting-tests compiles formatting.cpp with ../../src/formatting.cpp and
links only turjan::core. The same policy source is compiled by the application;
there is no test-side implementation fork. typelior-paragraph-formatting is a
bounded 20-second core-only CTest. Standalone suite is seven tests; the app's full
configured source/installed suites now contain thirteen. The optional Home PDF
inspection script is an explicit separate tool, not a normal-build dependency.

## Character-format SDK boundary

The engine API is now 0.2.0 because Paragraph/TextEditor native layouts gained
character spans and view-local typing state. Consumers explicitly request 0.2,
preventing an old SDK from being selected under the same minor version. Rebuild
all static consumers. Core remains independent of GUI/shaping/renderer discovery;
no new dependency, normal-build download or persistent schema is introduced.

The core-only character command target consumes characters.cpp without fonts,
widgets or persistent IO. It is the eighth headless model test and the fourteenth
full application-suite test. The engine is not given a GUI test dependency.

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

## Book character typography (2026-12-02)

Core-only discovery now requires SDK 0.6. Add typelior-character-typography for inheritance, mixed selection, pending input, validation and exact history; no fonts, native GUI or storage are required.

## Paragraph/architecture increment (2026-12-02)

SDK 0.7 discovery and the new core-only line-spacing contract executable extend the host/model suite without fonts or widgets.

## Paragraph pagination (2026-12-03)

Discover SDK 0.8 and add the headless pagination command/history/inheritance executable, using public engine plus the existing host formatting policy.

## Table band removal

Core discovery requires SDK 0.8.1. The separate table_removal.cpp executable tests
public deletion commands without FLTK/fonts/storage; add typelior-table-band-removal
to the existing headless suite with a bounded timeout.

## Preferred table widths (2026-12-04)

Require SDK 0.9 and add typelior-table-width-model, a core-only physical-value,
no-op/validation, snapshot/history/import and band-preservation contract.

## Structural tables (2026-12-04)

Require engine SDK 0.10 and add typelior-table-selection-tests from table_selection.cpp, registered as typelior-table-selection-model. This target links core only and owns synthetic in-memory documents.

## Merge/split preparation (2026-12-04)

Installed standalone model tests require SDK 0.10.1 because the cell-selection fixture now calls additive logical grid lookup symbols.

## B.1 spanning cells (2026-12-04)

Require SDK 0.11 and register the core-only typelior-table-merge-model target for ownership, split/refinement, history and mixed-operation qualification.

## B.2 (2026-12-04)

Add core-only table_topology.cpp as typelior-table-topology-model (30-second bound), using SDK 0.11.1. Tests remain owned by Typelior.

## Vertical cell alignment (2026-12-04)

Register the SDK 0.12 vertical cell alignment contract as a core-only CTest target with a bounded timeout. Existing workflow targets remain independent.

## Row heights (2026-12-04)

Register the bounded headless row height contract target against SDK 0.13; no GUI is introduced into model tests.

## Table sections 1.2/1.3: sizing and cell geometry

Require coherent SDK 0.14; existing model invariants remain regressions.


## Table appearance extension

Table appearance uses the existing engine border/shading/preset model, native private-draft controls and conditional v16 persistence. Tests cover model transformations, native draft acceptance/cancellation, readonly, isolated reopening and shared PDF/raster paint. See docs/RECOVERY.md and [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan).


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Adds the independent header prefix topology/history regression executable to host qualification.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Require matching SDK 0.17 / writer 0.1.11 for changed table properties; existing test ownership stays with Typelior.

## Row continuation build contract

Require rebuilt SDK 0.18.0 / writer 0.1.12 wherever these installed components are
consumed. Layout adds synthetic row-fragment and independent PDF/raster fixtures;
viewport adds a serial two-view native input test. Existing fixture ownership and
optional dependency separation remain unchanged.

## Placement/corpus increment (2026-12-07)

The new floating-placement contract links only installed/source turjan::core and requires SDK 0.19.3. It tests existing frame values and atomic placement, not layout or GUI.

## DOCX workflow test (2026-12-07)

`typelior-docx-workflow-tests` links typelior-docx-files and typelior-recovery and runs in an isolated output folder as `typelior-docx-workflow-model`. It needs the engine's docx component and SDK 0.20.1, so it is part of the application build rather than the core-only model tests.

## Outline consumer boundary

Standalone model discovery requires engine 0.21.0 for the outline property exercised by DOCX workflow and checkpoint v22. Native/UI and optional render dependencies remain separately requested.

## Mixed selection SDK boundary

Engine 0.22 adds canonical mixed-block selection commands and ordered paragraph
insertion. Writer 0.3 routes document selection/geometry to that authority. All
static consumers rebuild together; recovery/DOCX wire formats are unchanged.
The host adds core-only block-selection contracts and a serial native Ctrl+A/
physical-drag regression without private document fixtures.

## Signed-indent model baseline (2026-12-08)

Installed model consumers require Turjan 0.22.3 for the newly admitted signed side-indent values. Existing source/installed build ownership is unchanged.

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

## Note policy/appearance increment (2026-12-09)

typelior-note-numbering-tests links the existing DOCX/recovery facilities. Its
synthetic headless CTest covers canonical labels, reference typing isolation,
current page contexts, history, v29 bytes and strict DOCX settings/gap contracts.

## Managed endnote profile (2026-12-10)

Source consumers require SDK 0.30 behavior. The existing endnote model probe now checks a positive owned note text selection and negative cross-story range; ownership/recovery/DOCX rejection stay unchanged.

## Managed footnote profile (2026-12-10)

Installed discovery advances to SDK 0.31; source model/history/recovery fixtures
retain the same canonical representation and conditional checkpoint v27-v29.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Requires SDK 0.32; existing note-numbering model target also qualifies authored marker history/no-op, DOCX and conditional v30 recovery without a new dependency.


## SDK 0.33 consumer boundary

Standalone model/recovery consumers require SDK 0.33 because the shared host codec now addresses default-header/image/tab v31 fields. Existing source-tree targets are reused without a second package discovery.


SDK 0.34 is the required installed model/geometry ABI for this compatibility package. Native consumers additionally require writer 0.16. Source fixtures and generated outputs remain isolated beneath the supplied build tree.


## Book compatibility increment (Windows profile qualified)

The standalone model consumer discovers SDK 0.35; old recovery/identity contracts remain enabled.


## Structured-report compatibility (implementation in qualification)

Require rebuilt SDK 0.36 when testing against installed core; source and installed identity/recovery contracts remain distinct.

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

The standalone model consumer now requires SDK 0.42, matching the public TableProperties placement ABI. Parent builds reuse an existing matching core target.
