# Installed native viewport qualification

An independent project consumes installed writer paged-view/renderer targets and
FLTK images for actual window capture. It builds no engine source-tree aliases.
One display-dependent executable uses the checked-in pinned regular font and an
explicit build-tree artifact directory. The optional Python test uses Pillow,
pypdf and Poppler to compare the actual screen with the independently rasterized
PDF. A CTest fixture orders producer before verifier; both have finite timeouts.
Dependencies are explicit SDKs, not network downloads. Tests use synthetic content.

Step 4.1 adds a separate native-editing executable over installed paged-view.
Its display-required test supplies only the checked-in pinned regular font and
uses process-local clipboard 0. The existing viewport and independent screen/PDF
fixture remain separate, so native input does not replace geometry qualification.

The separate native-repaint executable consumes installed widget/renderer packages,
uses only the pinned font and tests actual window damage/pixels. It checks retained
pending pages, partial typing/cache reuse, offscreen/idle no-ops and cursor overlays;
final partial pixels must equal a full repaint after reflow/history/page changes.
It supplies a build-directory prefix for light/dark/pale selection PNG captures,
links FLTK images for encoding, uses no user state/system clipboard and has a finite timeout.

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

## Book character typography (2026-12-02)

Require SDK 0.6 when consuming installed public structures; existing native synthetic viewport/repaint/editing and independent PDF tests remain the package contracts.

## Paragraph/architecture increment (2026-12-02)

SDK 0.7 is required to consume grown canonical line structures through the installed paged-view adapter.

## Paragraph pagination (2026-12-03)

Require installed Turjan SDK 0.8 so viewport geometry tests compile against matching paragraph layout definitions.

Viewport qualification consumes rebuilt SDK 0.9.0 and writer 0.1.2 for the public
Table ABI and reusable width gesture implementation. Synthetic native tests remain
sequential and use explicit artifacts/fonts and private clipboard slot 0 only.

## Structural tables (2026-12-04)

Require fltk-writer 0.1.3 and Turjan SDK 0.10 after structural editor state/public Table changes. Existing native viewport/edit/repaint/PDF regression targets rebuild against the installed packages.

## B.1 spanning cells (2026-12-04)

Require fltk-writer 0.1.4 and engine 0.11, rebuilding native editing/repaint/viewport/PDF clients for the changed LayoutCell stride.

## B.2 (2026-12-04)

Requalify installed engine 0.11.1 and writer 0.1.5 through the existing view/edit/repaint/PDF suite.

## Vertical cell alignment (2026-12-04)

Require coherent SDK 0.12 headers/archives after the Story ABI change; existing viewport geometry/paint tests remain the regression boundary.

## Row heights (2026-12-04)

Require SDK 0.13 and writer 0.1.7 for coherent clip geometry and native paint/input regression.

## Table sections 1.2/1.3: sizing and cell geometry

Require SDK 0.14/writer 0.1.8 for current geometry and input/paint regression.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Adds serial native repeated-header two-view regression using explicit font/capture directory; installed writer 0.1.10/SDK 0.16 required.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](../../docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Require matching SDK 0.17 / writer 0.1.11 for changed table properties; existing test ownership stays with Typelior.

## Row continuation build contract

Require rebuilt SDK 0.18.0 / writer 0.1.12 wherever these installed components are
consumed. Layout adds synthetic row-fragment and independent PDF/raster fixtures;
viewport adds a serial two-view native input test. Existing fixture ownership and
optional dependency separation remain unchanged.

## Cell keep dependency minimum

The installed paged host/viewport requires engine 0.18.1 explicitly because the
new cell keep behavior is tested, while writer API/ABI compatibility stays at
0.1.12. This rejects an older behavior package at configure time. Core-only
consumers retain their compatible 0.18.0 minimum.

## Nested continuation increment (2026-12-06)

SDK 0.18.2 adds the serial native nested-flow test, linking installed writer/renderer and using an explicit artifact/font path.

## Connected span increment (2026-12-06)

Adds serial installed span-flow native editing/resize checks, requiring writer 0.1.13 and SDK 0.18.3.

## Fragment alignment increment (2026-12-06)

Adds a serial installed aligned-cell input/shared-view test with explicit font/artifact paths; SDK is 0.18.4.

## Tall-row and property increment (2026-12-06)

Installed native consumers require SDK 0.18.5, retaining writer 0.1.13 API. Existing serial span_flow test now also covers an individually tall row inside the spanning group.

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

Installed viewport consumers use SDK 0.19.1 and unchanged writer 0.1.14 API. GUI qualification remains serial and Windows scoped.

SDK minimum is 0.19.2. Recursive nested-row layout/PDF/Word-observation checks are renderer-gated; the native nested-row campaign is serial and consumes installed writer 0.1.14. No new dependency or application ABI is introduced.

## Rotated navigation increment

The installed viewport profile requires the current SDK 0.20.3 and writer 0.1.16.
A serial rotated-navigation target uses the existing pinned font and synthetic
input boundary, with a 40-second bound. It adds no component runtime dependency
or production executable mode. Broad existing viewport assertions stay unchanged.

## Consistent outline SDK consumers

The public style-value extension requires engine 0.21.0 and writer 0.2.0. All static source/installed consumers must rebuild together. The host also requires fontchooser 0.2.1 for reliable native mouse acceptance. Normal configuration remains offline. Native test builds additionally provide typelior-docx-render using existing codec/font/layout/render modules; it does not add a production document engine.

## Mixed selection SDK boundary

Engine 0.22 adds canonical mixed-block selection commands and ordered paragraph
insertion. Writer 0.3 routes document selection/geometry to that authority. All
static consumers rebuild together; recovery/DOCX wire formats are unchanged.
The host adds core-only block-selection contracts and a serial native Ctrl+A/
physical-drag regression without private document fixtures.

## Physical tile patch consumer

The installed writer minimum is 0.3.1 so native qualification cannot silently link
the older tile-stretch implementation. The existing repaint executable owns the
new initial mixed-cell ink fixture; no additional GUI campaign runs concurrently.

## Resolved rotated layout patch

SDK minimum 0.22.1 supplies peer-height rotated frames and consistent content-fit
measurement. Writer 0.3.1 and public type layouts are unchanged. Static consumers
relink; recovery/DOCX wire formats are unchanged.

## Installed formatting-mark consumer (2026-12-08)

The new typelior-formatting-marks executable consumes installed writer 0.4.0 public headers/targets and links images for native captures. It runs serially with an explicit bundled font and isolated output directory (timeout 40 seconds). Native tests must not overlap other native campaigns.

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

Installed viewport consumers require writer 0.11 / SDK 0.29. Existing native tests
remain serial and synthetic; this change qualifies ABI-compatible consumers rather
than claiming new physical note rendering.

## Managed endnote profile (2026-12-10)

Writer 0.12 / SDK 0.30 consumers add a serial two-window endnote-input probe. It exercises actual retained note hits, local navigation/selection, typing/history and callback identity without desktop input or clipboard use.

## Managed footnote profile (2026-12-10)

Writer 0.13 / SDK 0.31 consumers run the same two-window input fixture in footnote
mode via a third argument. CTest keeps both modes serial with unchanged timeouts.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Requires SDK 0.32 / writer 0.14. Both serial note modes additionally resolve and select canonical outbound/return navigation targets with retained geometry.


## Note interchange qualification (2026-12-10)

The two note modes additionally link the optional turjan::docx target and begin from strict exported/reimported synthetic documents. This is a host test dependency, not a fltk-writer runtime dependency.


## Header/image integration

The new header-input fixture runs serially with test-owned native windows, local event injection and bundled font; it exercises zoom/hit/key input, image deletion, Undo and two shared views.


SDK 0.34 is the required installed model/geometry ABI for this compatibility package. Native consumers additionally require writer 0.16. Source fixtures and generated outputs remain isolated beneath the supplied build tree.


## Book compatibility increment (Windows profile qualified)

The installed native consumer requires SDK 0.35 and writer 0.17 to match footer and frame geometry.


## Structured-report compatibility (implementation in qualification)

Require rebuilt SDK 0.36 / writer 0.18 for installed native contracts; run windows serially after compilers settle.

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

The installed table-controls consumer adds one serial display-dependent CTest
using a pinned explicit font and isolated artifact directory. It links only the
public paged-view/images targets. Native fixtures run after compilers finish and
never read private documents or use OS input/clipboard.

The installed native consumer requires SDK 0.42 and writer 0.24. Extend table-controls to corner click/move/resize and lower-corner cell selection; no app-specific toolbar dependency enters this fixture.
