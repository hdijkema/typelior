# Reusable formatting consumption (writer 0.24.1)

The app requests/links fltk-writer::formatting alongside its native views, in source
and installed modes. src/formatting.cpp now contains only the host font adapter;
no reusable formatting implementation is compiled in the app. Model workflows use
the same public component. Existing UI/recovery behavior is retained.

# Typelior build and component consumption

Typelior is a separate executable consuming fltk-writer::view, never compiling
writer implementation files directly. Default source mode adds the sibling writer
checkout as a CMake subdirectory so each engine change is immediately testable.
TYPELIOR_WRITER_SOURCE explicitly selects another checkout. No downloads occur.

TYPELIOR_USE_INSTALLED_WRITER switches to find_package(... COMPONENTS view),
exercising a separately installed core/view package and normal CMAKE_PREFIX_PATH.
The writer package owns its utf8proc/FLTK requirements. C++20 matches the public API.
Examples and writer tests default off when writer is included as a subproject;
Typelior does not forcibly modify a caller's cache options.

TYPELIOR_NATIVE_TESTS enables the actual application smoke and separate public-API
integration scenario. Both require a display and have 20-second timeouts. Component
unit tests remain in writer; Word reference inputs/workflows belong to Typelior.
Windows/MSVC is the first validation target; portability is not established by it.
Packaging/installers and an all-open-source toolchain qualification remain future work.

Native-test builds link fltk::images into Typelior for the optional screenshot
argument; ordinary builds do not enable that test hook/dependency.

The optional image target is imported in the parent CMake scope: writer may have
found FLTK only inside its subdirectory, where imported targets remain scoped.

TYPELIOR_MODEL_TESTS defaults on independently of display-required tests; tests/model
can also configure standalone against an installed headless core SDK.

TYPELIOR_REFERENCE_PYTHON is an opt-in executable path for the standard-library
verify-baseline.py test. It regenerates synthetic inputs and checks reviewed Word
metadata without COM or a Word installation. With the current model/recovery,
native and offline reference options enabled, each source/installed suite contains
thirteen tests; the standalone headless model configuration contains seven.

## Paginated preview

TYPELIOR_PAGED_PREVIEW defaults ON. Source mode enables writer's optional paged
view; installed mode requests view and paged-view explicitly. App links paged-view
and locally generated preview-fonts.cpp, exposing the feature only to main.cpp.
Diagnostic mode can be selected OFF without renderer SDKs. The legacy integration
executable still exercises the diagnostic public API; tests/viewport independently
qualifies the installed paginated API and actual screen/PDF output.

embed-fonts.cmake verifies unmodified bundled font hashes and compiles arrays for
working-directory-independent preview use. These are preview fixtures/defaults,
not a restriction on future installed/document fonts. Normal builds fetch nothing.
All additional SDKs are explicitly discoverable packages or CAIRO_ROOT/FriBidi_ROOT.

## Step 4.1 host adapters

Enable C as well as C++ for the independently provisioned pinned SQLite source.
Recovery.cmake builds SQLite and the host checkpoint/recovery library; no SQL code
is added to writer. Reuse sibling fltk-css sources in a static app target without
FetchContent; TYPELIOR_CSS_SOURCE is explicitly overrideable. Compile maintained
light/dark CSS into a generated private header for Presentation.

Model tests add the headless editing scenario; recovery tests add host storage.
Native builds with the optional Python add actual application restart/abrupt-writer
qualification. --smoke still bypasses user storage; --recovery-smoke is test-only
and requires an explicit path. Source and installed writer modes exercise the same
host code, CSS resources and SQLite implementation.

The first application shell also consumes the sibling fltk-toolbar through its
existing CMake subdirectory/alias. The already-provided FLTK target prevents its
fallback download path. TYPELIOR_TOOLBAR_SOURCE is an explicit override. No custom
application-specific toolbar widget was created; toolbar owns its registered heap
buttons. The ribbon repository currently has no compiled component/API to consume.

## Reusable native ribbon

Typelior links fltk-ribbon::fltk-ribbon. TYPELIOR_RIBBON_SOURCE selects the sibling
checkout in source mode. TYPELIOR_USE_INSTALLED_RIBBON defaults to the installed
writer choice and requests find_package(fltk-ribbon 0.1 CONFIG REQUIRED) instead.
Supply fltk-ribbon_DIR or its install prefix alongside writer/engine SDKs. No
download is introduced. fltk-toolbar remains linked for its reusable SvgButton;
the ribbon itself does not require toolbar/CSS/engine libraries.

Native smoke checks real ribbon callbacks, collapse/focus/workspace geometry,
translation and contextual table availability in addition to existing editing and
recovery tests. Source and installed app suites contain twelve tests.

## Home paragraph formatting

The executable compiles src/formatting.cpp as the shared headless host policy for
font/style/paragraph controls. tests/model compiles the same source against core
without a display/font dependency. The application suite now includes a thirteenth
test, typelior-paragraph-formatting; standalone headless tests contain seven.
The compiled font catalog expands to twelve verified Serif/Sans/Mono faces. No
engine/widget dependency or download is added to ordinary configure/build/use.

## Offline ribbon icon resources and theme dependencies

include(cmake/embed-icons.cmake) verifies and compiles the pinned local SVG subset
into a private generated header. No additional GUI/rasterizer dependency or fetch
is added. fltk-css now tracks and embeds its canonical theme files itself.
Typelior consumes the exported standard themes and does not generate a private
theme header or maintain parallel theme copies.

## Gallery SDK 0.2

Installed ribbon discovery now requires 0.2, matching its composed Gallery API and
flat preview/grid implementation. Both source/installed consumers are rebuilt;
no engine, persistence, font or standard-library dependency changes.

## Style definition SDK boundary

Managed styles change native document/paragraph layout. Consumers require Turjan SDK 0.3 and rebuild statically. Normal configuration remains offline. Typelior owns the new core-only style feature contract; source/installed consumers use the same authority.

## Focused property dialogs

Add style_properties.cpp beside style_dialog.cpp in the application target. It
composes existing FLTK controls and the standalone header from TYPELIOR_CSS_SOURCE;
no extra engine, static ABI, file-format or runtime dependency is introduced.

## Font-resource SDK update

Static engine consumers now require turjan-docengine 0.3.1 for immutable font
resource replacement/variation inputs. Rebuild consumers consistently; no normal
configuration download or authored/persistent format change is introduced.

The paginated app compiles FontCatalog and StylePreview, linking Windows dwrite
only at the host boundary. Native Windows tests additionally compile the synthetic
font probe and register resource/UI CTests. The independent pypdf/Pillow/Poppler
proof stays an optional developer invocation; no new runtime package is introduced.

## Independent font chooser

Source mode adds the local fltk-fontchooser subdirectory; installed mode resolves
its 0.1 package through TYPELIOR_USE_INSTALLED_FONTCHOOSER (defaults to the writer
package mode). The app alone links fltk-fontchooser::fltk-fontchooser and compiles
font_chooser.cpp. No dependency enters writer/Turjan/headless model policy. Normal
configuration stays offline; a new consumer package path must be explicit.

The installed UI path now requires fltk-fontchooser 0.1.1 for native pointer/theme
feedback and fltk-ribbon 0.2.1 for the public DialogLauncher. Source mode uses the
same sibling repositories. No dependency is introduced into the engine/editor.

## SDK 0.4 integration

Appended engine character/shaping/layout/palette structures require consistently
rebuilt 0.4 consumers. Explicit package requirements reject older 0.3 archives.
Typelior's local CSS target includes the flat-scheme source; its installed ribbon
path requires compact-profile 0.3. Normal dependency discovery remains offline.

Current dropdown-composition update requires ribbon 0.3.1 / fontchooser 0.1.2. Source and installed
consumers retain native FLTK controls and independently verify the updated package.

The reusable fltk-colorchooser 0.1.0 is a separate source/installed dependency,
controlled by TYPELIOR_USE_INSTALLED_COLORCHOOSER and TYPELIOR_COLORCHOOSER_SOURCE.
It links only FLTK, while the app owns canonical color commands and private style
drafts. Installed ribbon minimum is 0.3.2 for caption/specialized chooser behavior.

Installed UI now requires fltk-fontchooser 0.1.3 and fltk-colorchooser 0.1.1
so stale static archives cannot retain the modal popup stacking bug. Source mode
uses the corresponding sibling implementations. No engine dependency changes.

## Font tab and effect delivery (2026-12-01)

Package discovery/export now requires rebuilt Turjan SDK 0.5 for appended
character/shaping structures. Native fontchooser source/installed consumers use SDK 0.2
for expanded list presentation. Core-only discovery still excludes GUI/layout/render
dependencies; normal builds remain offline.

## Style-pane and raster qualification (2026-12-02)

Typelior composes the existing fltk-dock 0.2 component through explicit source or installed mode. TYPELIOR_USE_INSTALLED_DOCK defaults with installed-writer mode; TYPELIOR_DOCK_SOURCE selects a sibling checkout. Source mode disables implicit FLTK downloads. Installed ribbon minimum 0.4 is needed for context hooks, flat list rows and gallery membership. style_pane.cpp is app workflow and links the generic dock target.

## Table interaction and window placement (2026-12-02)

Use source/installed fltk-cell 0.1.1 and fltk-utils 0.1 in addition to dock 0.2.1. Source cell integration disables optional CSS/examples/tests and reuses existing FLTK targets, avoiding downloads/duplicate stylesheet linkage. Native tests build a focused style-table executable with the same production sources/resources and register four serial DPI cases. Public SDK consumers are checked independently.
## Synthetic native fixture isolation

Native app/system-font/recovery UI tests are RUN_SERIAL as well as the existing
style-pane cases. The native test-support build includes the process-local input
boundary only in smoke mode. Normal startup retains ordinary FLTK input; builds
without TYPELIOR_NATIVE_TESTS do not require that helper in the event path.

## Paragraph/architecture increment (2026-12-02)

Application now compiles the separate private Paragraph module and explicit UI/recovery fixture implementation files, retaining existing CLI/native test options. Installed numeric controls require fltk-utils 0.1.1. Canonical models require SDK 0.7.

## Dutch catalog delivery

The application and separate native style-pane target both compile translations.cpp.
No generated/external gettext runtime or build-time scripting dependency is added.
Native application smoke qualifies built-in Dutch and English dialog/chrome reload.

## Paragraph pagination (2026-12-03)

Installed dock discovery now requires 0.3.0, matching source mode and the shared native tab/menu corrections used in current packages.

## Ribbon refresh and table editing (2026-12-03)

Compile tests/ui/gallery_refresh.cpp into the existing diagnostic application;
normal startup never invokes it. Installed mode requires fltk-writer 0.1.1 with
Turjan SDK 0.8.1 for additive row/column deletion commands. Source mode consumes
the same public methods without adding dependency downloads.

## Preferred table widths (2026-12-04)

Compile the separate synthetic native table_resizing.cpp into the diagnostic
application path. Installed writer minimum is 0.1.2 (engine SDK 0.9), while ordinary
startup never invokes the fixture. Current model tests add a core-only width case.

## Structural tables (2026-12-04)

Installed writer discovery now requires 0.1.3. The application adds src/table_properties.cpp and tests/ui/table_selection.cpp to its existing production/test boundary. Test fixtures remain private entrypoints, while production composes the host menu/dialog. Source and installed builds use Turjan SDK 0.10.

## Shared menu correction (2026-12-04)

The complete sibling fltk-css CMake target now replaces manual compilation of
three implementation files. It supplies its embedded standard themes as well as
ordinary widget styling. A small function scopes static/offline/no-example/no-test
subproject options without changing sibling projects; typelior-css remains an
alias used by existing app/test linkage. This fixes omission of the reusable
standard-theme provider. No library source is copied into Typelior.


The local Office CSS files and preview-theme.h.in generation are removed. fltk-css
0.3.3 owns ribbon roles, compact property text and embedding/configure dependencies
alongside its standard themes. Typelior consumes theme_source directly.

## B.1 spanning cells (2026-12-04)

Installed writer discovery requires 0.1.4 with SDK 0.11 value layouts. Source builds compile the same reusable merge/split API; no new application dependency is introduced.

## B.2 (2026-12-04)

Require installed fltk-writer 0.1.5 for split/join symbols. Source fallback and existing build profiles remain explicit.

## Word reference refinement (2026-12-04)

Require installed fltk-ribbon 0.4.1 for disabled-menu keyboard behavior. Source builds use the same component. No new document engine or image-rendering dependency.

## Vertical cell alignment (2026-12-04)

Require writer 0.1.6 (engine 0.12) for the new canonical alignment ABI/API. Native icon embedding automatically validates the expanded manifest.

## Row heights (2026-12-04)

Require writer 0.1.7 for SDK 0.13 public layouts and row commands; local SVG embedding validates the expanded manifest.

The expanded native smoke has a bounded 45-second timeout. The old 20-second limit expired during the sustained table/property campaign; an isolated full diagnostic completed successfully. Headless document workflow retains its existing bound.

## Table sections 1.2/1.3: sizing and cell geometry

Require writer 0.1.8 for coherent SDK 0.14 model/layout APIs.


## Sizing/appearance qualification

System-font UI runs the same expanded table campaign; its earlier 30-second limit expired during the nested stage. An isolated successful run took 38.5 seconds, so the bounded timeout is 60 seconds. This is separate from application smoke (45 seconds) and headless tests.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.

## Repeated header increment (2026-12-05)

Requires writer 0.1.10 and SDK 0.16 for repeated header metadata and caret occurrence.

See engine docs/TABLE-HEADERS.md and Typelior [table chapter](docs/ROADMAP.md#tables-table-editing-plan) for contracts, qualification and open flow limits.

## Table flow and insertion increment (2026-12-05)

Link new table insertion module/native fixture, SDK 0.17, writer 0.1.11 and utils 0.2.0.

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

## System-font campaign diagnostics

The system-font smoke includes the complete dialog/table campaign. A measured complete run took 59.3s against the former 60s cap; its aggregate budget is now 90s. The resize publication check still requires the current revision within five seconds. Stage timing and repeated bounded runs qualify this budget; it is not a production latency guarantee.

The bundled-font application smoke executes the same expanded dialog/table
campaign; its earlier 45s cap was also exceeded with progressing checks. Both
full variants now have the same 90s aggregate limit. Per-operation assertions
and publication deadlines are retained.

## Nested continuation increment (2026-12-06)

Installed paged hosts require SDK 0.18.2 for nested band continuation. Writer remains 0.1.12; rebuild static consumers.

## Connected span increment (2026-12-06)

Installed paged hosts require SDK 0.18.3 and writer 0.1.13 for connected span pages and safe width/height gestures.

## Fragment alignment increment (2026-12-06)

Installed paged hosts require SDK 0.18.4 for physical-fragment vertical alignment; writer stays 0.1.13.

## Tall-row and property increment (2026-12-06)

Static host now compiles table_cell_widths.cpp and requires SDK 0.18.5 for tall logical span-row continuation. Writer API remains 0.1.13.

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

Installed paged hosts now require SDK 0.19.1 for observed short-fit expansion. Writer API remains 0.1.14.

SDK minimum is 0.19.2. Recursive nested-row layout/PDF/Word-observation checks are renderer-gated; the native nested-row campaign is serial and consumes installed writer 0.1.14. No new dependency or application ABI is introduced.

## Placement/corpus increment (2026-12-07)

SDK minimum is 0.19.3 for placement tests. TYPELIOR_TEST_EXTERNAL_DOCX is opt-in and adds tests/corpora only with an explicitly prefetched cache. Configuration/test execution never downloads fixtures; the separate fetch.py is a developer action. No application runtime dependency is introduced.

## DOCX Open/Save (2026-12-07)

The application now needs the engine's optional `turjan::docx` component and SDK 0.20.1 (`Edit::replace_document`, `DocxOptions::first_id`). Source mode sets `TURJAN_BUILD_DOCX` before adding the writer subproject, which adds the engine; installed mode requires the `docx` component next to `renderer`. The static library `typelior-docx-files` (src/docx_files.cpp) is linked by the application and by the headless workflow test; `src/docx_actions.cpp` and `tests/ui/docx_files.cpp` are part of the application target. The vendored pugixml and miniz are private to the engine and add no Typelior dependency.

## D2 correctness increment

The application requires SDK 0.20.2 for Change::document_replaced. Rebuild source/installed consumers; no recovery payload change is required.

typelior-docx-native runs the dedicated isolated DOCX smoke stage serially. The broad application smoke remains registered with its unchanged assertions/time limit.

Installed mode requires writer 0.1.15 with the corrected engine 0.20.2 package dependency; source mode reuses that same component tree.

Installed host discovery requires SDK 0.20.3 for modern relative table widths and explicit compatibility output. Writer remains 0.1.15; its 0.20.2 minimum accepts this compatible patch.

Installed writer minimum is 0.1.16 for clearing the physical navigation goal on explicit selection; SDK remains 0.20.3. Test-only complete key injection changes no normal-startup event handling.

## Consistent outline SDK consumers

The public style-value extension requires engine 0.21.0 and writer 0.2.0. All static source/installed consumers must rebuild together. The host also requires fontchooser 0.2.1 for reliable native mouse acceptance. Normal configuration remains offline. Native test builds additionally provide typelior-docx-render using existing codec/font/layout/render modules; it does not add a production document engine.

## Mixed selection SDK boundary

Engine 0.22 adds canonical mixed-block selection commands and ordered paragraph
insertion. Writer 0.3 routes document selection/geometry to that authority. All
static consumers rebuild together; recovery/DOCX wire formats are unchanged.
The host adds core-only block-selection contracts and a serial native Ctrl+A/
physical-drag regression without private document fixtures.

## Physical tile patch consumer

The installed writer minimum is 0.3.1 for correct document tile sizing and Windows
fractional-DPI sampling. This is a private presentation fix; the engine 0.22 and
recovery/DOCX interfaces are unchanged. Existing static applications must relink.

## Resolved rotated layout patch

SDK minimum 0.22.1 supplies peer-height rotated frames and consistent content-fit
measurement. Writer 0.3.1 and public type layouts are unchanged. Static consumers
relink; recovery/DOCX wire formats are unchanged.

## Color-picker patch dependency

Installed builds require fltk-colorchooser 0.1.2 for correct rectangular hover
repaint and silent cancellation after lost native capture. Source checkout builds
consume the same component. Other library/model/file requirements are unchanged.

Installed builds now require fltk-colorchooser 0.1.3 for grabbed hover ownership
and bounded overlapping-hex repaint; source builds consume the same component.

## SDK requirements (2026-12-08)

Installed builds now require writer 0.4.0 for the public formatting_marks view API and Turjan 0.22.3 for signed physical paragraph side indents. Source builds use the sibling checkouts. No new dependency or network fetch is introduced.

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

Installed application builds require writer 0.11 / engine 0.29, matching the
DocumentState note-policy ABI. Source builds reuse existing component discovery.
The application gains no new native widget or dependency.

## Managed endnote profile (2026-12-10)

Installed application builds now require writer 0.12 / SDK 0.30, matching note geometry/context behavior. Source targets retain the same dependency ownership; no host-owned painter or new persistence field is added.

## Managed footnote profile (2026-12-10)

Installed application discovery requires writer 0.13 / SDK 0.31 footer behavior.
Source mode consumes the same shared allocator; no application painter/state is added.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Installed discovery requires SDK 0.32 / writer 0.14 for authored note markers. Source mode consumes the same canonical/DOCX code and conditional v30 recovery. No host-owned painter/widget is added.


## Header/image integration

Header/image editing requires installed SDK 0.33 and writer 0.15 or corresponding source targets; host font/document and test workflows rebuild against those layouts.


## Memo compatibility increment (qualified Windows profile)

The Windows synthetic review-profile consumer reuses the ordinary renderer, font catalog, DOCX file reader and checkpoint codec. Python fixture setup is headless and explicitly supplies its owned source/output paths. Source/installed consumers require SDK 0.34 and writer 0.16 for the appended graph/line layouts.


## Book compatibility increment (Windows profile qualified)

Requires SDK 0.35 / writer 0.17 for installed mode. The independent small book fixture/model/layout target complements the private read-only acceptance campaign.

The generic typelior-document-input probe is a separately built native test consumer.
Its CTest input is synthetic; an explicit private path is only a local read-only
acceptance run. RUN_SERIAL keeps native windows separate from other input tests.


## Structured-report compatibility (implementation in qualification)

Require SDK 0.36 / writer 0.18. Synthetic structured fixture/model/native targets qualify local controls, conditional table appearance, continuous section headers, contents references and v34 recovery without private source data.

## Equal-width column delivery

SDK 0.37 / writer 0.19 require rebuilt consumers for authored column metadata and retained input geometry. Column conversion/layout modules remain in the headless engine; independent synthetic model/native/OPC tests remain in Typelior. Normal configuration adds no downloads or dependencies.

SDK 0.37.1 / writer 0.19.1 pin the Word-reference column-flow correction; rebuilt source and installed consumers must use the corrected paginator.


## Scientific document delivery

SDK 0.38.0 / writer 0.20.0 pin the scientific AST/image ABI. Native science fixture/profile and independent OPC tests extend source qualification; no private document is a CTest input.


## Margin-relative sidebar increment

The source application requires SDK 0.39.0 / writer 0.21.0. Independent margin fixture, complete headless profile and serial owned native input extend the Windows qualification without reading private files in CTest.


## SDK 0.40 / writer 0.22

Matching static rebuilds are required for new paragraph fill/spacing and derived publication/measurement data. Engine core owns document_index; layout owns paragraph_cache. Host CTest adds independent repeated-image/paragraph fixtures, cold-versus-cached phase measurement and serial owned native event-to-flush checks. Installed consumers require the same SDK generation; normal configuration adds no downloads.


## Immediate input ABI (SDK 0.41 / writer 0.23)

Matching static consumer rebuilds are required for shared registry/page storage
and private derived flow checkpoints. The installed engine includes shared_vector.h;
local paragraph patching and flow checkpoints remain private implementation modules.
The host adds cold-versus-incremental inline-flow qualification and a test-only
actual-application typing probe with explicit isolated recovery. No new dependency
or normal-build download is introduced.

The main target also compiles tests/ui/split_probe.cpp, whose implementation and
CLI entry point are guarded by existing test-capture/paged-preview definitions.
It adds no production dependency or normal-build download. The existing installed
layout table-performance test covers private cached split preflight with synthetic
input; large private input qualification is explicit and outside CTest.

The host compiles src/table_toolbar.cpp and consumes matching SDK 0.42, writer 0.24 and fltk-utils 0.3. Static packages/headers must agree; the final host also builds against installed utilities to qualify public exports.

The ordinary host suite adds the offline synthetic Word-target harness guard.
It verifies that rejected/unsupported/failed targets cannot become compatibility
passes, without requiring the public 164-file cache or a Word installation.
The harness registration uses the existing optional TYPELIOR_REFERENCE_PYTHON
interpreter, rather than a variable incidentally set by a dependency subdirectory.
A native-only build without Python remains supported.
