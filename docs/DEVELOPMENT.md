# Reusable formatting extraction (2026-12-13)

Writer 0.24.1 supplies the public headless formatting component; Typelior uses it
instead of owning the paragraph query/command implementation. The full editor,
document dialogs/panels and document ribbon belong in writer; generic primitives
retain their own libraries. See [ADR-121](../../fltk-writer/docs/adr/121-reusable-editor-and-environment.md)
for file/HTTP, printing and optional object-model boundaries. Only this first
formatting slice has moved; the application UI/controller migration continues.

# Architecture and development

Current source-backed [ownership audit](ARCHITECTURE.md#ownership-audit-2026-12-13):
the engine and editable canvas are separated, but reusable editor dialogs/actions
still need extraction from Typelior into optional fltk-writer UI. The single
ROADMAP records that correction; QUALITY distinguishes delivered behavior/tests
from this planned component boundary.

Typelior is the standalone word processor and application-level test host for
Turjan++ and fltk-writer. Turjan++ owns the standalone engine; fltk-writer owns the
reusable native widgets. Typelior consumes public APIs without a second text model.
Anathrion remains a separate consumer with SQLite/ZC4/clinical storage adapters.

```
Typelior menu/command -> Document::edit -> immutable snapshot and shared history
                                      -> live range transforms
                                      -> view redraw and app status notifications
```

The default application has one central editable paginated view over a background
layout session, native menus/toolbar, shared extra windows and automatic SQLite
recovery. Whole-paragraph formatting and undo/redo use canonical commands. DOCX
files open and save through the File menu (see [the DOCX plan](ROADMAP.md#docx-docx-support-plan));
Scheme and AI services remain later work. The separate diagnostic preview remains selectable through
TYPELIOR_PAGED_PREVIEW=OFF.

## Windows source build

From this repository, with CMake/CTest on PATH (or use Qt Tools' full paths):

```powershell
cmake -S . -B build/Release -G "Visual Studio 17 2022" -A x64 `
  -DTYPELIOR_NATIVE_TESTS=ON `
  -DCAIRO_ROOT=C:/devel/dependencies/cairo-1.18.6/sdk `
  -DFriBidi_ROOT=C:/devel/dependencies/fribidi-1.0.18/sdk `
  '-DCMAKE_PREFIX_PATH=C:/devel/dependencies/utf8proc-2.12.0/install;C:/devel/dependencies/harfbuzz-15.2.0/install;C:/devel/dependencies/freetype-2.15.0/install;C:/devel/dependencies/libunibreak-8.0.1/sdk;C:/devel/zc5/FLTK/fltk-css/build/install-release'
cmake --build build/Release --config Release
ctest --test-dir build/Release -C Release --output-on-failure
& .\build\Release\Release\typelior.exe
```

Default source mode uses ../fltk-writer. TYPELIOR_WRITER_SOURCE selects a different
checkout. Local SDK hints find FLTK 1.4.5 and utf8proc 2.12.0. Installed mode uses
TYPELIOR_USE_INSTALLED_WRITER=ON with an SDK built with
FLTK_WRITER_BUILD_PAGED_VIEW=ON. Add that SDK prefix (or fltk-writer_DIR) alongside
the dependencies above. The verified full SDK is currently
C:/devel/zc5/FLTK/fltk-writer/build/install-paged. Normal configuration downloads nothing. The qualified build is
Windows/MSVC; an entirely open-source toolchain and other platforms remain release
gates. Source grants and retained original root license are explained in LICENSES.

## Verification ownership

Writer retains unit contracts, minimal native component tests and installed-package
consumers. Typelior owns workflows, reference campaigns and future performance and
Word comparison scenarios. TYPELIOR_NATIVE_TESTS enables two display-required tests;
TYPELIOR_MODEL_TESTS enables the headless bookmark/field scenario independently.
Set TYPELIOR_REFERENCE_PYTHON to a Python 3.10 executable for an additional offline
Word metadata check. This does not invoke Word or require pywin32.

The model test can configure with no FLTK dependency:

```powershell
cmake -S tests/model -B build/model-headless -DCMAKE_PREFIX_PATH="C:/devel/zc5/FLTK/fltk-writer/build/install-ui;C:/devel/zc5/FLTK/turjan-docengine/build/install-full;C:/devel/dependencies/utf8proc-2.12.0/install"
cmake --build build/model-headless --config Release
ctest --test-dir build/model-headless -C Release --output-on-failure
```

The [reference protocol](../tests/reference/README.md) documents generation, a
working optional pywin32 Word capture, bounded process ownership and independent
PDF/XML review. Six full captures now succeed; normal builds never need Word.

## Separate phase 2 experiments

- [Typography](../poc/typography/README.md): installed core/HarfBuzz/FreeType,
  pinned font bytes, metrics/shaping/raster-size independence; 1/1.
- [Structure](../poc/structure/README.md): table/cell, anchored image, note,
  linked text-box story and review attachment; 1/1. This is a research graph,
  not a writable application sidecar.
- [Rendering](../poc/rendering/README.md): same positioned glyphs to bitmap/PDF,
  embedded subsets/Unicode and independent geometry/image verification; 2/2.

These projects configure independently. Their dependencies are selected for the
subsequent writer adapters. The current paginated Typelior preview now uses those
qualified dependencies through separate writer targets.

## Phase 2 milestone evidence (before the phase 3 increment)

Windows Release source and installed app suites pass **4/4** with the optional
offline reference check enabled; standalone headless scenarios pass 1/1. Writer
component/headless/installed checks pass as recorded in
[phase 2 results](ROADMAP.md#stage2-phase-2-results-and-phase-3-entry-gate). The native preview screenshot was visually
inspected but is not a production layout baseline.

Phase 2's foundation/research gates are complete. The next gate at that milestone was ordered
story/block topology in canonical DocumentState/history, as required by
[ADR-027](../../fltk-writer/docs/adr/027-canonical-stories-and-blocks.md), before
connecting rich objects to UI. Initial layout/viewport and later actual typing,
DOCX, recovery and review follow that gate. See [quality targets](QUALITY.md) and
[module map](MODULES.md). Every maintained source/build/script has an adjacent design.
fltk-ribbon is a separate reusable native UI repository; its implemented slice is documented below.

## Phase 3.1 update

Canonical structure now lives in core DocumentState/history, with new public-API
scenarios in tests/model/structure.cpp. Source/installed suites now pass 5/5 and
the standalone installed-core scenario project 2/2. The optional installed shaping
adapter has its own [headless tests](../tests/shaping/README.md), passing 1/1.
See [phase 3 delivery journal](ROADMAP.md#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered) for architecture/data flow and remaining
paragraph/line/page work. Earlier phase 2 evidence above is historical foundation
qualification, not an assertion that phase 3 implementation has yet to start.

The initial 3.1 profile is now delivered through optional fltk-writer::layout.
Its [installed test project](../tests/layout/README.md) passes 5/5, including actual
canonical bitmap/PDF output and upstream bidi conformance. [Current phase 3 results](ROADMAP.md#stage3-phase-3-progress-basic-layout-and-native-viewport-delivered)
replace the intermediate remaining-layout note above. At that milestone the 3.2 page viewport was next; it is now delivered below;
ordinary Typelior still uses diagnostic views and retains its existing dependencies.

## Step 3.2 native pages

The default preview uses a shared LayoutSession and independent
Fl_Paged_Writer_View widgets. [The component architecture](../../fltk-writer/docs/VIEWPORT.md)
explains ownership, background publication, twip/screen transforms, tile caches,
errors and limits. [Installed viewport tests](../tests/viewport/README.md) include
actual screen/PDF comparison; tests/layout now uses the production renderer for
the existing four-page independent text/font/geometry proof.

Source and installed preview suites pass 5/5 each; viewport passes 2/2; layout
passes 5/5. Fixed preview fonts (four unmodified Liberation Serif 2.1.5 faces) are
compiled from resources/fonts after hash verification. Upstream license/authors
are retained there. These stabilize preview/reference output; the future document
font resolver must also support installed and embedded document fonts and report
substitution. No font resource is fetched at runtime or normal configuration.

The real current executable is build/Release/Release/typelior.exe. Ctrl+wheel
zooms each view, mouse dragging selects, and scrollbars/PageUp/PageDown navigate.
The View menu exposes left zoom/fit and workspace color. No text typing/saving
is promised yet. Source/installed smoke builds can capture with
`typelior --smoke output.png`. [Relocation notes](../../fltk-writer/docs/RELOCATION.md)
record the new workspace and validated application configurations.

## Step 4.1 / initial application shell (2026-11-29)

The current app now has one central editable page view, native menus and a reused
fltk-toolbar. Format commands affect the whole active paragraph: bold, italic,
size and alignment. Extra windows share the document/layout/history through View/
New window. Normal startup restores the local working document or starts empty;
there is no longer a visible Add paragraph demonstration field. --smoke retains
synthetic multi-page data for repeatable qualification only.

[Editing architecture](../../fltk-writer/docs/EDITING.md) explains input, groups,
window ownership and open platform limits. [Recovery](RECOVERY.md) records the
plaintext SQLite path, checkpoint/frontier schema, concurrency, retention and tests.
Provision unmodified SQLite 3.54.1 with TYPELIOR_SQLITE_SOURCE (default shared
C:/devel/dependencies/sqlite-3.54.1); exact hashes are in cmake/sqlite-source.json.
Normal configuration performs no downloads. fltk-css and fltk-toolbar checkouts
are explicit sibling dependencies, overrideable by their TYPELIOR_*_SOURCE values.

Step 4.1 is in progress, not fully qualified. Real Windows IME/dead-key candidate
UI/cancellation, external clipboard, dictionary/visual-bidi motion and queued vertical
keys during pending layout remain open. A host translation callback is implemented;
complete catalogs/gettext runtime distribution are not bundled. Further ribbon controls and multiple persistent documents remain later work.
The independent engine relocation is completed as documented below.

## Independent Turjan++ engine (2026-11-29)

The engine now resides at ../turjan-docengine from the Typelior checkout.
Headless model/recovery/shaping/layout consumers request turjan-docengine and use
turjan headers/namespace/targets directly. fltk-writer owns native widgets and
finds the engine checkout or SDK. The current independent engine SDK is
C:/devel/zc5/FLTK/turjan-docengine/build/install-full; the widget SDK is
C:/devel/zc5/FLTK/fltk-writer/build/install-ui. Installed app builds require both
prefixes (or their respective DIR settings), plus external library SDKs.

Namespace/repository extraction changes no SQLite payload fields/version. An
optional TYPELIOR_PREVIOUS_CHECKPOINT plus TYPELIOR_PREVIOUS_PAYLOAD regression
reopens a synthetic pre-extraction file and compares exact re-encoded bytes.
Do not point that test at real data. The consolidated roadmap is [ROADMAP.md](ROADMAP.md);
source/ABI consumers must rebuild. Step 4.1's platform qualification stays open.

## Theme roles and logical word navigation

Office CSS supplies separate scrollbar track, thumb/arrow-button and arrow colors,
overriding the universal selection accent for scrollbar widgets only. Native FLTK
scrolling/painting remains in use; UI themes do not change authored paper or PDF.
The optional smoke screenshot captures both light and dark variants for visual QA.

Ctrl+Left/Right moves by the engine's basic logical word/punctuation tokens;
Ctrl+Shift extends selection. These commands reuse core utf8proc/grapheme handling
and work without current page geometry. Punctuation, apostrophes, Unicode spaces,
paragraph separators and table barriers have explicit policies in the TextEditor
contract. Dictionary/UAX29 and visual-bidi word segmentation remain open.
Ctrl+Backspace/Delete invokes erase_word with paragraph-clamped spans or one
separator join at an edge, exact selection deletion and one atomic undo step.
Original caret/reference metadata is retained; table/document barriers are no-op
without a new revision/history. The separate word-deletion scenario is core-only.

## First editable table workflow

Insert/Table (Ctrl+Shift+T) asks for 1..16 rows/columns using existing FLTK controls.
On Insert, the active paged view delegates to TextEditor::insert_table; one atomic
split/table edit enters the first cell. Typing/Enter stay in that cell story,
Tab/Shift+Tab navigate, alignment formats touched paragraphs in one story, and
Table/Delete table is undoable. Background layout measures complete equal-column
rows; rendering and PDF use its exact rectangles. Recovery serializes the existing
v1 Table/story graph unchanged. Images and rich whole-table selection remain open.

Qualification now includes tests/model/tables.cpp, tests/layout/tables.cpp with
verify-tables.py, native editing/repaint scenarios, app smoke and isolated SQLite
roundtrip. See [phase 4 evidence](ROADMAP.md#stage4-phase-41-progress---initial-editor-and-typelior-application) and the shared roadmap.

## Image resource foundation

The core now owns optional decoded RGBA8 pixels on anchored image objects. Ordinary
snapshots/history share immutable pixels; independent recovery import copies them.
The app codec reads v1/v2, writing v2 only when resources exist, while SQLite schema
and image-free v1 bytes remain unchanged. This resource step precedes image layout,
file dialogs and clipboard insertion; none of those are enabled yet.
See [ADR-036](../../fltk-writer/docs/adr/036-owned-image-resources.md).

## Native ribbon (2026-11-29)

The sibling fltk-ribbon now provides a standalone C++17/FLTK Group/Page/Ribbon SDK.
Typelior defines Home, Insert, View and context-controlled Table tools, mapping
buttons to existing execute commands and status from the active canonical view.
fltk-toolbar SvgButton supplies owned DPI-aware original icons; CSS remains a host
concern. Ribbon and engine have no mutual dependency. No document model/history or
SQLite format change accompanies this UI work.

Ctrl+F1 collapses/expands chrome; F6 focuses native tabs. Tab keys/mnemonics reuse
FLTK. Narrow groups scroll horizontally and overflowing tabs have a native pulldown.
The workspace supports 600x450 minimum size. App smoke verifies geometry without
authored edits, runtime translation and actual contextual deletion/undo.

Installed app builds additionally require fltk-ribbon_DIR pointing to
C:/devel/zc5/FLTK/fltk-ribbon/build/install/lib/cmake/fltk-ribbon (or that prefix).
TYPELIOR_USE_INSTALLED_RIBBON can independently select source/installed consumption.
[Component API/build](../../fltk-ribbon/API.md) and
[reuse decision](../../fltk-ribbon/docs/adr/001-native-composition.md) describe ownership.
Key tips, full accessibility qualification, galleries and richer table commands
remain open; native ribbon introduction does not complete step 4.1.

## Table row/column insertion (2026-11-30)

Contextual Table tools now provides Rows/Columns groups; Table menu actions share
execute commands. Public view wrappers call TextEditor, which resolves the selected
cell's canonical row/column, performs one atomic Edit band insertion and enters the
corresponding new cell with original undo registration retained. Primitive edits
allocate only new cells, inherit neighboring styles and preserve all existing IDs.
Layout recomputes row placement/equal widths; existing grid damage removes stale ink.
Recovery retains the same v1 fields. Tests cover model, native/read-only/cross-window
undo, partial/full paint, width recomputation, actual ribbon callbacks and 3x3 recovery.
Deletion/merges/custom widths and nested table authoring/layout remain later work.

## Nested tables (2026-11-30)

The same Insert/Table dialog/helper now targets body or cell story. Canonical
TextEditor/row/delete commands preserve the nearest owner and parent-caret undo.
Recursive table_rows measurement passes padded content width down and total height
up, placing whole outer rows through existing pagination. Deepest rectangles drive
hits; unchanged Cairo/native damage handles nested clipping/grid. Independent nested
PDF/raster and actual app captures qualify the new path, with explicit 16-level,
page-fit and same-story selection limits. Recovery still uses existing v1 fields.

## Insertion and formatting direction (2026-11-30)

The [capability map](INTERFACE-CAPABILITIES.md) translates the owner's Word ribbon
references into current model support, missing properties and concrete delivery
packages. It distinguishes reusable interaction controls from authored document
styles and transient structural selection. The next direction combines useful
insertion controls/icons with mixed character formatting and richer table commands;
full Word-like ribbon painting remains a later pass. No new command, model field
or widget is implemented by this planning update.

## Future hosted object editors (2026-11-30)

[ADR-039](../../fltk-writer/docs/adr/039-hosted-object-editors.md) records the owner's
external-editor/subwindow proposal. Typelior owns explicit activation and provider
adapters; the engine owns typed native object resources, renderable representation
and atomic commands/history. That typed payload/exchange model is still future work.
Editors return data rather than writing live Document/recovery state. Validate target
identity/content version and publish one result; preserve the original on cancel or
failure. Display/PDF should use a retained representation without requiring an editor.
No process is launched and no generic plugin framework or OLE adapter is added by
this architecture update.

## Functional Home paragraph formatting (2026-11-30)

The Home ribbon now provides real family/size controls, six copied paragraph-style
presets, a three-button gallery, selected-paragraph B/I/alignment, indent controls
and a modal spacing/indent dialog. src/formatting.h/.cpp contains reusable headless
host policy over canonical Edit::set_style; menus and controls preserve the same
history/storage authority. Mixed values are queried across all touched paragraphs;
an uncommitted focused size entry is not overwritten by status polling.

Font families are Liberation Serif, Sans and Mono, with twelve exact bundled OFL
2.1.5 faces. The pinned original archive and all TTF hashes are recorded; no runtime
OS lookup/download is needed for these choices. Generated bindings cache owned font
bytes and share faces. The optional Home PDF proof independently requires embedded
faces from all three families and renders the production PDF for visual QA.

The formatting scope is whole touched paragraphs in one body/cell story, including
half-open/reversed selection rules. This delivers usable existing model properties;
mixed character runs/word-only formatting, underline/color/highlight, a linked
stylesheet, automatic next-style and full font discovery remain later work. Preset
application preserves explicit page-break-before. Existing v1 encoding retains all
resolved values; no schema/model or engine SDK changes.

Source/installed app suites contain thirteen tests; the standalone core policy
suite has seven. See [Home policy API](../src/formatting.h.design.md),
[implementation](../src/formatting.cpp.design.md) and the optional
[actual-controls/PDF proof](../tests/model/verify-home-output.py.design.md).

## Ribbon foundation and component reuse (2026-11-30)

Typelior consumes the same independently buildable fltk-ribbon Column, SplitButton,
Gallery and responsive Page API. It supplies CSS-aware existing SvgButtons and a
pinned MIT Fluent System Icons subset. Sources/licenses/hashes are local; no normal
build downloads. Presentation outlives all stylesheet-borrowing controls. Absolute
CSS configure dependencies keep generated theme data current, and parse errors
surface their actual diagnostic.

[The ribbon API](../../fltk-ribbon/API.md) describes ownership, compact priorities,
modal group panels, native menus and limits. [ADR-002](../../fltk-ribbon/docs/adr/002-ribbon-foundation.md)
records reuse, including source/API inspection of fltk-cell: it draws/edits data-table
cells and does not replace widget layout. It is therefore not a ribbon dependency.
[Icon provenance](../resources/icons/README.md) and
[compilation](../cmake/embed-icons.cmake.design.md) document artwork integration.

Source and installed contracts qualify layout, native menu cancellation, gallery
overflow, compact priority, shared-control panels/Escape and exact destruction.
App smoke additionally changes a real font from its compact panel and undoes the
canonical edit. Optional actual captures include home.png.font-panel.png. Group
panels currently use Close/Escape and block outside clicks; modeless dismissal,
key tips, richer previews, full installed-font choice and character-run formatting
remain explicit future work.

## Flat style previews and expanded grid (2026-11-30)

The separate style Fl_Choice is replaced by one six-preset Gallery with flat
GalleryItem tiles, independent AaBbCc samples/captions and fixed paging/expand
arrows. Normal/Heading 1/Title remain first in the strip; the grid also exposes
Heading 2/Subtitle/Quote. Translation copies captions; status sets checked state
from canonical paragraph styles and reveals newly selected items. Native UI sample
fonts illustrate serif/sans/mono, weight and size; exact bundled-face document
shaping remains the renderer's responsibility. This is not linked-style inheritance.

The actual expander opens the same items in a grid. Escape/outside click cancel;
Enter/Space applies the existing choose_style command with one undo entry. Smoke
verifies both light/dark opening cancels without a revision, then applies Quote and
undoes it. Capture mode writes .styles-popup.png and .styles-popup-dark.png. The
component's scoped dispatcher and nested-panel lifetime contracts are documented
in its 0.2 API/ADR-003. Installed consumption now requires 0.2. Unsupported create/
edit-style bottom commands and live document hover previews are not presented.

## Compact ribbon height (2026-11-30)

Ribbon height now fits its selected page: normally 150 instead of 166 logical
pixels, with additional clearance only for native horizontal overflow. After
constructing/theming the actual view, Application calls layout_chrome to place it
immediately beneath the fitted ribbon. Subsequent height callbacks resize only
chrome/view geometry. Source/installed app tests pass 13/13 each; actual light/dark,
grid/narrow captures and the embedded-font PDF proof pass. No authored layout or
storage format changes.

## Selected word/letter formatting (2026-11-30)

Family/size/B/I now target actual selected graphemes. With a caret they select the
active window's future typing attributes; no authored revision appears until input.
Paragraph alignment, spacing, indents and six presets retain paragraph scope.
Presets reset direct spans; undo/redo uses the same canonical history. System-font
browsing, decorations, linked style definitions and paragraph-mark/advanced typing
geometry remain pending. The diagnostic nonediting view retains its older paragraph
controls; production paginated Typelior uses character commands.

Read [engine API](../../turjan-docengine/API.md#character-formatting-sdk-02),
[span implementation](../../turjan-docengine/src/character_format.cpp.design.md)
and [ADR-042](../../fltk-writer/docs/adr/042-selected-character-formatting.md). SDK
0.2 changes native object layouts, so core/full/widget SDKs and all consumers rebuild.
No new runtime dependency or normal-build network action is introduced.

SQLite schema is unchanged. The explicit codec writes exact legacy v1 without
spans/pixels, v2 for pixels only, and v3 for spans (including any image resources).
Existing files remain readable and the frozen v1 bytes unchanged. Old binaries
cannot read/edit v3 safely; this is backward reading, not forward compatibility.
See [codec](../src/checkpoint_codec.cpp.design.md).

Tests cover core-only maps/queries/Unicode/cells/history, actual selected-word/letter
callbacks and pending font insertion, native independent windows/input/undo,
partial/full mixed-size painting, recovery and independent mixed-font PDF/raster.
Optional smoke captures .characters.png with a selected styled cafe word, alongside
existing light/dark/grid output. Native body/cell fixtures and scripts live in
[model characters](../tests/model/characters.cpp.design.md),
[layout characters](../tests/layout/characters.cpp.design.md) and
[PDF verifier](../tests/layout/verify-characters.py.design.md).

## Managed paragraph styles (2026-11-30)

Format/Styles and the Styles group launcher expose actual document definitions.
The private modal draft supports create, rename, delete, save and save/apply;
optional font/paragraph properties, base/next, positive left tabs and explicit
page-break choices use the same validated engine values. Cancel does not allocate
IDs or publish a revision. main.cpp submits one captured-revision command.

The six gallery commands use stable preset keys rather than mutable names, so
edited/renamed defaults remain usable. Custom definitions apply through the manager;
custom gallery membership is later work. Preview fonts update only when the
registry changes, including undo; ordinary typing/status polling does not redraw
all samples. Native preview remains illustrative, while body/cell/PDF geometry
uses canonical exact font runs. Static consumers now require/rebuild SDK 0.3.

See the [capability map](STYLE-CAPABILITIES.md) and
[ADR-043](../../fltk-writer/docs/adr/043-managed-paragraph-styles.md) for supplied
Word options and limits. Direct paragraph groups/text spans retain their existing
coarse/full-resolved precedence; complete Word styles are not claimed.

## Style Format menu and three-state controls (2026-12-01)

The compact manager now separates identity/base/next and resolved summaries from
Font, Paragraph and Tabs in its bottom-left Format menu. style_properties.h/cpp
owns private focused editors. Font B/I and paragraph page-break use the reusable
fltk-css Fl_Tristate_Check_Button; mixed is a gray dash meaning an absent inherited
property, off is explicit false. Labels/tooltips/legend explain the state.

Child OK modifies only the copied group; child Cancel preserves it and main Cancel
also discards accepted child drafts. Tabs has a native list and Set/Delete/Clear
all, with inheritance separate from explicit empty stops. Remaining rich property
entries are disabled until engine/layout support exists. The native paper preview
is illustrative and bounded, not a second document layout engine. Metadata/menu
labels use tr and parent ownership/modal lifetimes remain explicit in the designs.

Source/installed app suites pass 15/15 each; component contracts 3/3 and installed
checkbox consumer 1/1 pass. Actual optional child light/dark captures and production
PDF/font/Unicode proof qualify this Windows profile. No engine/API/payload change.
See [ADR-044](../../fltk-writer/docs/adr/044-style-format-subdialogs.md).

## System fonts, SDK 0.3.1

The Windows paginated app additionally links the platform dwrite library; Turjan
and core-only tests do not. Rebuild/install engine and writer, then source/installed
Typelior. All consumers request engine 0.3.1. No normal configuration downloads a
dependency. New per-source designs are linked from [modules](MODULES.md).

Native CTest includes --font-probe EXPLICIT_OUTPUT and --system-font-smoke. Ordinary
smoke/recovery fixtures keep deterministic bundles. The optional independent proof
uses developer pypdf/Pillow/Poppler: run tests/fonts/verify.py on font-proof after
CTest. Do not start the normal app merely to test; it would open user recovery.
Actual system-font captures use --system-font-smoke EXPLICIT_CAPTURE_PNG.

## Missing-face fallback tests

SDK 0.3.2 adds immutable synthesis inputs; rebuild engine/writer then both apps.
Run the existing font resource/UI tests and optional independent verifier. Forced
fallback always uses bundled regular outlines, and actual Century coverage is
conditional on installation and explicitly reported. All test documents/output
remain synthetic/isolated; neither Word nor user recovery is opened.

## Font chooser source/SDK modes

TYPELIOR_FONTCHOOSER_SOURCE points to the sibling repository. Installed mode uses
fltk-fontchooser_DIR (or prefix path) and defaults to TYPELIOR_USE_INSTALLED_WRITER.
Build/install the new component before the installed app; no normal-build network
fallback exists. Widget-native contracts live in that repository; actual canonical
row/command/nested-modal tests live in Typelior's existing app smoke. Use explicit
capture directories and run GUI suites sequentially after all builds finish.

## Character appearance and compact Font group

Use engine 0.4 and rebuild static clients, writer UI, CSS 0.1.2 and ribbon 0.3 before
installed Typelior. Source mode compiles the corresponding local code; all discovery
stays offline. The shared Font property editor uses inheritance for definitions and
keep-existing for direct selection. UI theme CSS, last-color preferences and authored
document paint remain separate. See [capabilities](STYLE-CAPABILITIES.md) and
[progress](ROADMAP.md#stage4-phase-41-progress---initial-editor-and-typelior-application).

## Font dropdown composition

Home reuses Fl_Input_Choice for sizes, Fl_Font_Chooser for searchable font names
and CSS-wrapped Fl_Menu_Button for commands. fltk-css normalizes native compound
field chrome; fontchooser follows that field geometry. fltk-ribbon adopts actual
host-styled menu controls instead of constructing a differently styled inner menu.
The native FLTK event loop, items, keyboard and callback ownership remain intact.

## Color component and grouped font settings

fltk-colorchooser supplies independent palettes/editor (FLTK only); Home and private
Font dialogs translate and consume its results. Source builds expect the sibling
checkout; installed builds need fltk-colorchooser 0.1.0 and ribbon 0.3.2. The color
component's API/modules/individual designs explain its native numeric reuse and
rectangular plane. apply_color remains the canonical host command boundary.

Font sections use ordinary label/line boxes. Font-only preview resets only synthetic
paragraph geometry, uses natural point scale where possible and centers the sample.
Tracking/scale/baseline/kerning were subsequently delivered in SDK 0.6 with a
functional Advanced tab; advanced OpenType authoring remains open. See STYLE-CAPABILITIES and the shared roadmap.

## Dropdowns inside modal dialogs (2026-12-01)

The family and color component popups now use FLTK's own modal-menu mechanism,
which gives native Windows ownership and restores the containing modal on close.
Installed minimum versions are fontchooser 0.1.3 and colorchooser 0.1.1. Application
dialogs must not compensate with global always-on-top flags.

Home, Modify style and Font/Style font share one point-size list through the host
font adapter. All size fields are editable native Fl_Input_Choice controls; empty,
decimal-comma parsing and private draft validation retain their existing meaning.

## Word-style Font page (2026-12-01)

The host composes native controls in one Font tab. fltk-fontchooser 0.2 supplies the
expanded family list; native face/point lists and full color buttons keep the three
columns and color/effect/preview hierarchy. Highlight remains a separate ribbon
command. Effect checkboxes are tri-state for inherit/mixed and enforce enum/caps/
relief exclusion. OK returns one validated draft; Reset and Cancel remain private.
See [style scope](STYLE-CAPABILITIES.md) and the shared roadmap/ADR-054.

Turjan 0.5 owns authored effects and common layout/paint; fltk-writer only presents
that result. Host checkpoint v6 appends effects conditionally, preserving legacy
readers/encodings and SQLite schema. Full static consumers must be rebuilt.

## Styles pane and shared actions (2026-12-02)

Click the Styles group's lower-corner launcher or View/Styles pane to open the
right tool panel. Drag/double-click its title or use its native panel controls to
float/redock/hide it. Right-click a gallery tile (or Menu/Shift+F10) for style
actions. The list has the same actions through each row's native dropdown. Show
preview renders the actual style name; Options filters used styles or sorts names.

```mermaid
flowchart LR
  Ribbon[Gallery tile / row menu] --> Queue[StyleCommand + stable key]
  Queue --> Host[Application captured-revision action]
  Host --> Draft[Private dialog / validation and fonts]
  Draft --> Engine[Turjan atomic Edit]
  Engine --> Views[Shared writer views and style metadata]
  Dock[fltk-dock bounds] --> Pane[StylePane native composition]
  Pane --> Queue
```

Apply, Update from current formatting, Modify, Rename, next usage and custom-style
Delete are real commands. Delete is disabled for referenced bases/next styles and
presets. The current engine has paragraph styles only; no linked styles or disjoint
selection are simulated. Sparse optional booleans retain inherit/on/off, even when
an explicit value currently equals its base. Gallery membership, preview/filter/
ordering and docking are session UI state, not DOCX or checkpoint metadata.

fltk-dock 0.2 is reused rather than a new docking implementation; its narrow resize
callback lays out native rows after content geometry changes. fltk-ribbon 0.4 adds
generic context hooks/list rows/membership. Neither library depends on Turjan.
Controller lifetime, lazy visible previews and popup deferral are described in
[StylePane](../src/style_pane.cpp.design.md) and
[ADR-055](../../fltk-writer/docs/adr/055-style-pane-and-context-actions.md).

Installed mode also needs fltk-dock_DIR pointing at its lib/cmake/fltk-dock SDK
directory. A reproducible current native executable is built in
build/installed-font-tab/Release. The regular source-mode executable is in
build/Release/Release and was rebuilt after confirming no normal Typelior process
was open. Test launches use synthetic flags and never open normal recovery data.

## Screen text sampling (2026-12-02)

Renderer SDK 0.5.1 keeps canonical glyph positions but enables light raster-only
outline hinting, automatic black ink and opt-in RGB/BGR LCD sampling. fltk-writer
reads the Windows ClearType preference and invalidates only raster tiles when it
changes. Physical-DPI tiles remain distinct from authored twips. PDF and ink-bound
measurement stay unhinted/vector, and exports default to unhinted grayscale sampling.
[ADR-056](../../fltk-writer/docs/adr/056-screen-font-sampling.md) records limits.

## Native table interaction and placement (2026-12-02)

The styles pane uses one Fl_Table, with fltk-cell name/image/paragraph/menu cells.
Native table coordinates govern both paint and events. Resizing uses a dock hook
and explicit footer bounds. The old scroll-origin feedback and generic dock
background erase were reproduced before correction. See
[table controller](../src/style_pane.cpp.design.md) and
[interaction fixture](../tests/ui/style_pane.cpp.design.md).

fltk-cell 0.1.1 adds borrowed image/menu renderers; fltk-dock 0.2.1 fixes child-only
paint. fltk-utils 0.1 supplies FLTK/preferences-only main-window placement. These
are separate reusable components. Their source/installed switches follow writer
mode; installed builds need their package prefixes. The engine is unchanged.

Escape is ignored only as a native cancelled-close reason for main/shared editing
windows. File close and native X retain normal recovery checks. Menus and modal
dialogs retain Escape cancellation. Normal startup/accepted close restore/save
the main client rectangle, maximized flag and last available monitor profile.
Profiles use logical screen/work rectangles and DPI, not hardware identifiers.
Missing displays/settings fall back and clamp visibly; maximization preserves
the prior normal rectangle. This stores UI preferences, separate from document
SQLite. Synthetic app tests never read normal preferences. See
[utils API](../../fltk-utils/README.md).

The focused tests run real native dispatch and strict partial/full pixel checks at
four process-local scales. All top-level windows participating in a theme change
must be redrawn: the FLTK palette is process-global. Native menu timers retry past
queued activation events. These test details do not weaken the pixel comparison.

## Book character typography (2026-12-02)

The Font dialog now includes functional Advanced controls for horizontal scale, tracking, manual baseline and kerning policy/threshold. Shared native style/selection drafts resolve through Turjan 0.6 and the canonical preview; command routing, mixed state, typing and conditional v7 SQLite checkpoint payloads retain the same properties. See [contract, architecture, qualification and limits](../../turjan-docengine/docs/BOOK-TYPOGRAPHY.md). Paragraph direct/style dialog convergence and canonical line spacing/text-flow are the next package.

## Shared Paragraph dialog, first slice (2026-12-02)

Direct formatting and style definitions now use one private native composition
for alignment, side/first-line/hanging indents, before/after spacing, page-break
and live canonical preview. Tabs opens the existing editor; nested OK remains
private until Paragraph OK. Empty/gray means keep or inherit according to context.
Mixed state, explicit false/empty, atomic Undo and unsupported cell-break rollback
are qualified. No new engine or checkpoint/SQLite format is introduced here.
Canonical configurable line spacing and remaining text-flow rules are next;
this first slice does not claim their behavior or complete Word-dialog parity.
See [decision and next steps](../../fltk-writer/docs/adr/059-shared-paragraph-dialog.md).

## Current paragraph and architecture increment

See [current responsibilities and contracts](ARCHITECTURE.md) for SDK 0.7 line spacing, private host dialog composition, optional native numeric controls, recovery compatibility and explicit remaining architecture/performance work.

## Localized formatting dialogs

The application ships an en/nl catalog, owner-thread reload and a saved host language
choice. See [translation](TRANSLATION.md), the [formatting plan](ROADMAP.md#formatting-formatting-dialogs-delivery-plan)
and updated private property source designs. No document engine, payload or SQLite
schema change is needed for this UI increment. Native CSS remains in fltk-css.

## Paragraph pagination (2026-12-03)

Text flow -> private NamedStyle draft -> ParagraphFormatPatch -> one Document::edit
-> immutable snapshot/history -> Turjan page flow -> shared view/PDF geometry.
Three inherited optional flags preserve mixed/keep versus explicit false. The
host checkpoint codec conditionally emits v9; SQLite remains a host detail and
old v1-v8 documents keep their former byte profile. Static packages rebuild with
Turjan SDK 0.8; installed mode uses fltk-dock 0.3. See
[engine policy](../../turjan-docengine/docs/PARAGRAPH-PAGINATION.md).

## Current table/ribbon increment

Ribbon samples reuse resource-only StylePreview and the existing GalleryItem
list-row image API. No new widget/library is introduced. Image ownership and
invalidation are described beside application.h/main.cpp; the synthetic gallery
regression lives under tests/ui. Table band removal is canonical engine work,
with reusable paged-view entry points and host-only translated commands.
The [table plan](ROADMAP.md#tables-table-editing-plan) tracks widths/resizing and remaining work.

## Full table implementation track

Follow [table chapter](ROADMAP.md#tables-table-editing-plan) for scope/order and actual completion. Preferred widths
are engine state; the reusable view owns hit/drag/cancel and revision-safe commit.
The host adds automatic reset and persistence only. See SDK 0.9 TABLE-WIDTHS.md and
ADR-066 for CMake rebuild/format boundaries and guide-only feedback limitations.

## Structural selection and first table properties (2026-12-04)

Table tools/context -> fltk-writer view-local selection -> Turjan tracked cell
anchors -> normalized rectangle -> recursive paragraph formatting or atomic
clear/band operations -> immutable publication/history -> shared layout/overlays.
The host uses explicit selected paragraph IDs, never a cross-story TextRange.
Ordinary text selections retain their existing half-open paragraph behavior.

The reusable context hook belongs to fltk-writer, with snapshot/cell/range identity
and GUI-thread coordinates. Application composes native menus and shares command
IDs with the ribbon. Table Properties uses native tabs/controls and a private draft
in [table_properties.cpp](../src/table_properties.cpp.design.md). Widths, physical
alignment/indent and metadata validate through an isolated engine/layout preflight;
OK commits once, Cancel leaves shared state unchanged. No per-cell widgets or
application menus enter the document engine. Static packages rebuild for writer
0.1.3/Turjan 0.10.

Conditional v11 stores complete table properties while preserving exact older
profiles when not needed; SQLite schema is unchanged. Structural selection is
transient. TSV is plain copied text, not structured rich-table paste. Metadata is
retained but tagged-PDF/UIA export is still open. Row/Cell pages, spans/merge/split,
headers, border/shading, floating wrap and captions remain in the
[table plan](ROADMAP.md#tables-table-editing-plan). See
[ADR-067](../../fltk-writer/docs/adr/067-structural-table-selection.md).

## Shared theme and popup correction (2026-12-04)

Typelior now consumes the complete fltk-css CMake target and its embedded Office
and dark themes, just like Penthario. Ribbon roles and compact property-dialog
text are part of those shared library themes too. Typelior has no local CSS
theme/overlay files or generated theme header. Generic menu metrics (10px row spacing, 8px horizontal
item padding), borders, fields and tabs are inherited rather than duplicated.
No fltk-css regression caused the previous compact menu: the host was parsing
its older complete local CSS and omitted the shared theme provider.

The table popup also incorrectly added screen/window displacement to already
window-local coordinates. Fl_Menu_Item::popup does that conversion itself. Mouse
menus now anchor at the click; keyboard menus use the caret anchor, with native
screen-edge fitting. The native fixture checks nonzero window origins, both input
paths, light/dark styling and Dutch menu text. The missing column-distribution
translation is supplied. Canonical geometry, history and SQLite payloads do not
change. Full table functionality remains tracked in [table chapter](ROADMAP.md#tables-table-editing-plan).

## Ordered table implementation and grid queries

[table chapter](ROADMAP.md#tables-table-editing-plan) now orders six milestones and B.1 merge/split gates. Turjan
SDK 0.10.1 centralizes logical lookup for engine selection, band edits and layout;
owned-story traversal remains distinct from grid addressing. No existing public
value layout, UI command, checkpoint version or SQLite schema changes here.
Current tables remain rectangular. Span coverage and atomic content moves must
precede merged-cell UI; see the plan and fltk-writer ADR-068.

## B.1 cell spans, merge and split

Turjan SDK 0.11 owns unique cell stories plus optional explicit coverage; validation,
rectangle closure, atomic block movement/refinement, band edits and snapshot history
remain canonical. fltk-writer 0.1.4 forwards readonly-checked commands and resolves
span-aware separator widths from shared geometry. Typelior owns selection-aware
ribbon/context actions and a private native split dialog. Preflight layout stays
private; OK commits once, Cancel preserves the snapshot. No new custom widget.

One LayoutCell per owner drives text, hits, selection, grid ink and PDF. Vertically
connected spans remain indivisible page bands until later row-pagination work.
Conditional v12 stores complete keyed extents; exact older profiles and the SQLite
schema remain intact. Older applications reject unsupported v12. Static consumers
must rebuild. See the [engine contract](../../turjan-docengine/docs/TABLE-SPANS.md)
and [ADR-069](../../fltk-writer/docs/adr/069-cell-spans-merge-and-split.md).

## B.2 table split/join (2026-12-04)

Rebuild SDK 0.11.1 and fltk-writer 0.1.5 before building installed consumers;
reinstall the complete SDK when reusing an existing bundled install prefix, so
older include/turjan headers cannot shadow the selected SDK. Source and installed
application suites exercise the same host/native commands and core fixtures.

New table_topology.cpp covers the conservative neighbor/gap policy, references,
tracked independent editors and sustained history. Native table_selection.cpp
adds two-window body/nested campaigns. Recovery tests reopen after split/join;
layout fixtures emit split-table.pdf, joined-table.pdf and topology.json. The
optional Word runner performs actual Split and separator-delete operations; its
recorded baseline is checked offline during ordinary layout tests.

Current-row split rejects the first row and crossing vertical spans. Join requires
matching columns/widths/all current properties and only an empty unreferenced gap.
Implementation/API details: [ADR 070](../../fltk-writer/docs/adr/070-table-split-and-join.md).

## Table ribbon composition

The host now groups existing table commands into icon-based columns and a native
selection dropdown, using existing fltk-ribbon Column/SplitButton and shared CSS.
The pinned Fluent SVG subset supplies the artwork. No new widget, adapter, theme
role or engine/persistence change is required. See [ADR 071](../../fltk-writer/docs/adr/071-compact-table-ribbon.md)
and resources/icons/README.md for grouping, ownership and provenance. The native
application smoke provides functional regression and optional localized/themed/
narrow visual captures; builds continue to embed/hash local assets offline.

## Word-reference table ribbon

The supplied Word screenshot now drives hierarchy/alignment, not just group names.
Select and Delete are menu-only primary actions; their items use existing commands.
The split-table arrow retains Join next table without adding a fourth merge row.
Mode/query state comes from the same canonical table selection and editor policy.

Small commands use original 16px vector artwork and native left alignment; the two
prominent actions use 24px source artwork scaled through SvgButton. These sources
and licenses are recorded in resources/icons. No ribbon CSS is added to Typelior.
The shared component patch (fltk-ribbon 0.4.1) prevents Alt+Down entering disabled
menus while allowing an active menu beside a disabled primary action. See
[ADR 072](../../fltk-writer/docs/adr/072-word-table-layout-reference.md).

## Vertical cell alignment

The host dispatches ribbon/context Top/Middle/Bottom through the reusable writer
command; Cell properties capture root IDs and edit a private optional draft.
Canonical preflight and a revision-checked transaction combine table/column/cell
changes in one Undo. The engine owns Story metadata and complete-flow geometry;
the host owns conditional v13 recovery, native presentation and translations.
See [ADR 073](../../fltk-writer/docs/adr/073-vertical-cell-alignment.md) and
[recovery](RECOVERY.md). No host-specific ribbon CSS or new widget is introduced.

## Row height workflow

Cell size ? Row height opens the existing native properties dialog directly on
Row. Native callbacks edit private row drafts for one/selected logical rows;
preflight and one revision-checked transaction combine table/width/row/cell edits.
Turjan owns logical height rules, structural inheritance, history and final clip
geometry. Writer consumes those bounds for paint/input overlays; Typelior owns
translated controls and conditional v14 recovery. See
[ADR 074](../../fltk-writer/docs/adr/074-row-heights-and-clipped-cell-flow.md).


## Table sizing and appearance (2026-12-04)

Table sizing/appearance: native property controls collect private drafts, session preview validates canonical geometry, and revision-checked edits publish once. Shared engine styles/rendering implement fills and borders. Appearance preview uses a synthetic 3x3 sample and existing Fl_Box; there is no new app-owned widget implementation.


## Cell text orientation (2026-12-05)

Cell properties collects optional direction alongside width/row/alignment/margin drafts. A private canonical layout validates before one revision-checked edit. Existing renderer/writer helpers own all rotated geometry. Recovery v17 stores complete unique cell-ID/direction records; default legacy payloads remain exact.

## Repeated table headers (2026-12-05)

Row properties now offers Header rows (zero disables repetition), also reachable
from the table ribbon/context size controls. It edits a private Table draft,
validates merged-boundary compatibility, preflights canonical layout and commits
one expected-revision edit. Cancel/error leaves source/history unchanged.
The engine owns prefix membership and pagination; writer owns caret occurrence;
Typelior owns controls, translations and conditional v18 persistence. See engine
TABLE-HEADERS.md and writer ADR-078. No new reusable widget or dependency is added.
The icon is original MIT SVG and shares existing theme/DPI/disabled treatment.

Full row splitting, floating tables and broad physical-input/DPI qualification
remain open. Text-to-table conversion is not yet implemented.

## Table insertion and explicit scope (2026-12-05)

Insert/Table uses a shared `fltk-utils::SizeMenu` with a 10x8 rectangle picker.
Hover previews dimensions without editing. Arrow keys/Home/End choose a rectangle;
Enter/Space commit once; Escape/outside dismissal preserve source and restore
modal/grab/focus. The menu's further action opens native OptionalNumber fields
for 1..64 integral rows/columns. Exact counts remain constrained by available
page/cell width. Both paths use the same host insertion preflight on a private
Document/TextEditor and synchronous canonical layout, then one real view command.
Cancel, readonly and preflight failure publish nothing. A changed document while
the picker is open rejects its selection rather than silently targeting new text.

FLTK-utils owns primitive input/drawing and popup lifetime; Typelior owns labels,
theme callback, current source/revision, numeric dialog and commands. Existing
ribbon SplitButton composes the standard SVG action and native menu arrow. No
engine/SQLite/CSS dependency enters the utility. Source and installed utility
contracts exercise light/dark, four FLTK screen scales and popup restoration.
These synthetic native events are not physical mouse/keyboard qualification.

Deletion menus name selected rows/columns and their count; deleting the table and
its contents is separate from clearing selected cell contents. Readonly disables
destructive ribbon controls. See [table chapter](ROADMAP.md#tables-table-editing-plan) for remaining professional
row/cell, full physical/DPI, floating toolbar and accessibility gates.

## Contextual table design and menu images

Table layout and Table design are separate contextual pages, both hidden outside
cells. Layout keeps structure, sizing and cell alignment. Design hosts the shared
border/shading/header dialogs, five existing table presets and six appearance
flags. Native choice/check callbacks author one revision-checked property edit;
readonly is inert and Undo restores canonical and control state. These appearance
flags are independent of actual repeated-header count. No new engine property is
needed for these existing styles.

Table context SVGs use fltk-toolbar MenuIcons after complete submenu construction
and CSS application. Resolve final indices by command ID, since inserting children
into an earlier submenu shifts later numeric positions. The adapter preserves
original CSS text label type, native shortcuts/checks, and restores FLTK caption
ownership before cleanup. Use the source window screen for DPI, not monitor zero.
No application-specific ribbon CSS or custom menu painter is introduced.

Floating formatting toolbar and a live draft table preview remain open; the shared
style selector is currently a native choice, not a Word-style preview gallery.

## Row continuation increment (2026-12-05)

The Row checkbox edits TableRowHeight.allow_split in the private Table draft;
canonical layout preflight runs before publication. Engine owns measured lines,
per-cell cursors, header reservation and derived fragments; writer consumes them
for existing input/paint and suppresses unsafe fragment height drags. Recovery
v20 appends full row split sets, preserving old bytes when false. SDK/writer
versions are 0.18.0/0.1.12. See engine TABLE-ROW-CONTINUATIONS.md and writer ADR 082.

Only simple top-aligned horizontal outer rows are supported initially. Exact,
nested, vertical-span, rotated/aligned and keep-with-next flow remain intact or
fail on oversize. Full Word parity and physical input/DPI stress stay open.

## Cell paragraph links (SDK 0.18.1)

The existing Paragraph dialog writes canonical keep-next/keep-lines/widow values
for cell paragraphs. Engine row continuation now consumes feasible chains/tails
and relaxes impossible links first. Shared header reservation prevents an orphan
prefix. Writer uses the same source geometry; no widget/ABI/schema/recovery version
changes. See writer ADR 083 and engine TABLE-ROW-CONTINUATIONS.md. Nested/vertical
span/rotated/center-bottom flow remains open.

## Nested continuation increment (2026-12-06)

SDK 0.18.2 extends engine-owned row continuation between intact child row bands. Typelior owns synthetic nested layout/PDF/native/recovery qualification; writer paint/input paths and checkpoint v20 are unchanged. See [table chapter](ROADMAP.md#tables-table-editing-plan) and engine TABLE-ROW-CONTINUATIONS.md.

## Connected span increment (2026-12-06)

SDK 0.18.3 owns whole-logical-row span pagination. Writer 0.1.13 interprets flowed source_height markers safely and resolves continued separators using the logical row under the pointer. Host owns properties/recovery and synthetic tests. See engine TABLE-ROW-CONTINUATIONS.md and writer ADR 085.

## Fragment alignment increment (2026-12-06)

SDK 0.18.4 supports per-fragment center/bottom via normalized natural flow and shared place_cell emission. Word observation equipment and reviewed hashes are under tests/reference; native geometry/input and recovery remain host-owned. See writer ADR 086 and engine TABLE-ROW-CONTINUATIONS.md.

Table/row/cell increment: selected rows load aggregate rule/height/split values;
loading or changing scope never homogenizes source. Cell preferred width maps to
the shared grid through table_cell_widths, with explicit overlap rejection.
Geometry seeds use one ordinary row extent, excluding repeated headers. See
[table chapter](ROADMAP.md#tables-table-editing-plan) and source designs for semantic limits. SDK minimum is
0.18.5; static source and installed host/viewport consumers must rebuild.

Cell options/default margins require SDK 0.19.0 and writer 0.1.14 static rebuilds.
Tests belong to the host: cell_options layout/PDF, native nested option drafts and
v21 recovery. No-wrap/fit use explicit LF segments; source font height/style stay
unchanged. Exact Word spacing/autofit equivalence remains a separate reference gate.

The [7 December architecture/compatibility report](ARCHITECTURE-STATUS-2026-12-07.md)
separates implemented model/widget/host responsibilities, GUI/worker ownership,
full flow versus local paint invalidation, DOCX gaps and Word observation scope.
Eight new policy observations drive SDK 0.19.1 short-fit spacing. General noWrap
width/autofit equivalence and host marking/custom painting APIs remain open.

## Nested tall-row increment (2026-12-07)

SDK 0.19.2 reuses the row/span planner recursively; writer API 0.1.14 and checkpoint v21 are unchanged. Typelior owns `tests/layout/nested_row_fragments.cpp`, its independent PDF verifier, `tests/viewport/nested_row_fragments.cpp` and source-hashed Word observation equipment. Synthetic native tests use the process-local input boundary and observe deferred reveal timers. See [table chapter](ROADMAP.md#tables-table-editing-plan) and QUALITY.md for final campaigns and conservative packing/header-policy differences. Static source and installed consumers must rebuild.

## Placement/corpus increment (2026-12-07)

SDK 0.19.3 exposes set_object_placement; model/recovery/installed consumer targets qualify it. External corpus tests are optional, offline and use an explicit cache; see tests/corpora/README.md. No complete GUI/rendering qualification is inferred from this focused core increment.

## D2 preservation and file association (SDK 0.20.2)

Replacement notifications survive Undo/Redo and grouped history. Typelior uses them to require Save As across Open history boundaries, while ordinary edits retain their file association. Save rejects a changed snapshot after modal approval before writing. DOCX conversion retains narrow/equal saved grids and distinguishes actual RGB fallbacks from unresolved theme colors. Canonical state and recovery versions are unchanged; rebuild consumers with the updated Change header. Qualification is recorded in Typelior QUALITY.md.


## Modern percentage-width qualification (SDK 0.20.3)

Native layout and DOCX share the containing-text basis and export selects mode
15. Legacy percentage import is an explicit unsupported decision. The installed
layout test profile produces actual engine DOCX/native PDFs and independently
checks retained source-hashed Word measurements; it does not hide border deltas.
See source designs, the shared ROADMAP and QUALITY. The host still owns file and
loss decisions; no second model, checkpoint or widget geometry is added.

## Rotated navigation and native-test correction (writer 0.1.16)

Explicit view selection clears its previous physical arrow-navigation goal.
The host's synthetic non-text keys now carry an empty text payload/reset compose
state and restore all FLTK globals; native Windows polling could otherwise leave
printable bytes behind even when dispatch was suppressed. Normal application
compose/key behavior and canonical state are unchanged. A source-invariant,
installed two-window regression covers both rotations, reverse/Shift arrows and
zoom. Source designs and Typelior ROADMAP/QUALITY retain scope and evidence.

## Explicit private DOCX/Word PDF campaign

Build typelior-docx-io in tests/docx and typelior-docx-render in a paged native-test
host build. Run tests/docx/private_corpus.py with --inputs tests/testdocs, a fresh
--output build/<run>, --io <executable> and --renderer <executable>. Python/pypdf
is test equipment only. The harness copies/stamps inputs, compares two semantic
roundtrips plus recovery and retained line geometry, and reports paired Word PDF
page counts separately. Render PDF pages with Poppler and inspect images before
making visual-fidelity claims. No Word automation is needed for supplied PDFs.

Do not stage tests/testdocs or reports containing private names/content. No private
corpus is a required CI dependency. Commit only minimized, independently authored
regressions for each discovered feature/failure. Ordinary application recovery and
the user's running preview are excluded from test workflows.

## Mixed selection qualification

Build/test typelior-block-selection in the host model suite and
 typelior-document-selection in tests/viewport (the latter requires a display).
Engine 0.22/writer 0.3 must be installed/rebuilt consistently. Native suites run
serially and use generated documents/fonts; they do not touch recovery, native
clipboard or supplied private files. Whole-body Ctrl+A, table-paragraph-table
mouse dragging, themed paint, readonly and replacement/Undo are distinct assertions.
Use engine block_selection() in host formatting/status rather than reconstructing
a text-only range that rejects tables.


## Formatting marks and signed DOCX indents (2026-12-08)

Installed host builds require writer 0.4.0 and Turjan 0.22.3. The Home pilcrow and
View/Formatting marks shortcut (Ctrl+Shift+8) set per-view writer preferences;
Typelior applies them across its shared windows and persists formattingMarks.
The reusable adapter owns screen overlay geometry and bounded damage. No source,
normal page renderer, PDF or document history is changed by the toggle.

Signed paragraph side indents use existing Twips properties/checkpoint encoding.
Host centimeter fields admit negatives and relative controls preserve imported
outdents. The core validates, DOCX maps direct/style properties and retained
layout supplies margin origins/hit geometry. Strict import still reports columns,
contextual spacing, links/notes/headers/lists and other missing semantics. Selected
report labels now translate through Presentation; technical IDs remain visible.
See adjacent source designs, ARCHITECTURE.md, QUALITY.md and the single ROADMAP.md.

## Contextual paragraph editing

The shared Paragraph spacing tab now exposes No space between paragraphs of the same style, with Dutch translation and tri-state direct/style semantics. Application patch/query and update-style-from-selection propagate it through existing atomic edits. Engine 0.23/writer 0.5 and conditional recovery v23 must be built together. Canonical layout owns the measured behavior, including table row heights, rotations and keep reservations; see ADR 099 and QUALITY for scope.

## Hyperlink workflow

Insert/Hyperlink (Ctrl+K) edits selected text or the link under a caret. Context menus offer open/edit/remove/address-copy; ordinary body menus retain text actions and nonlink cells keep table actions. New links receive blue underline, but semantic target/tooltip remain independent of authored appearance. Cancel is private, OK/Unlink are canonical history edits. Native tests mock activation; normal explicit launches use host policy only. The evaluation document remains outside the strict admitted profile until all referenced content is modeled.


## Simple lists

Home/Paragraph contains bullet/numbering toggles. Format/Lists adds remove, restart
at one and continue previous list. Ctrl+Shift+L and Ctrl+Shift+7 share the command
path. Enter continues, empty-item Enter exits, Backspace at item start removes the
list. Undo includes semantic membership and derived counter changes.

Engine 0.25/writer 0.7 require rebuilt consumers; recovery v25 is conditional and
leaves list-free payload bytes/schema unchanged. tests/model/numbering.cpp, the
native DOCX smoke list probe, installed tests/layout/numbering.cpp and independent
DOCX package tests qualify the first profile. No chapter/style-linked numbering is
claimed. Original user corpus files stay read-only and untracked.

## Ligatures (2026-12-09)

Font / Advanced now exposes optional ligature policy through existing Fl_Choice,
style draft and canonical character commands. Inherit/Keep existing stays distinct
from explicit None; translated choices cover all 16 combinations. Cancel only
changes the private draft, OK commits once and Undo restores canonical formatting.
Recovery adds conditional v26; DOCX mapping and shaping belong solely to Turjan
0.26 (writer 0.8 rebuilt aggregate consumer). No new widget/library is needed.

The controlled test font is generated locally by optional FontTools/feaLib from
the pinned Liberation Serif input. It has a distinct family/PostScript name,
preserves upstream license notices, and uses unique cloned glyph identities to
discriminate liga/clig/hlig/dlig independently. Source hash is guarded; binaries
and private inputs are not committed. These deliberately mechanical ligature
outlines prove feature routing, not professional typography or Word parity.

## Endnote ownership prerequisite (2026-12-09)

SDK 0.27 / writer 0.9 distinguish endnote ownership while reusing existing note
stories, anchor maps and atomic history. Typelior recovery v27 preserves the new
roles. Numbering, inline reference geometry, note navigation/editing UI and DOCX
mapping are still separate gates. The renderer and strict DOCX path continue to
report/reject unimplemented note content; no invisible note is called supported.
The preceding ligature preview remains an independently qualified delivery.


### Preview artifact identity

Resolve the actual executable from CMake's generated target metadata / CTest
command, then copy that exact qualified binary and compare SHA-256. Do not assume
build/Release/Release/typelior.exe: the current local Release configuration sets
CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE to build/Release/table-spans, while an old
executable can remain at the conventional path. BUILD.txt records the source and
dependency revisions, scope and binary hash. Never launch or replace user windows
automatically. A preview is published only after its owning campaign succeeds.

## Atomic note references (2026-12-09)

SDK 0.28 / writer 0.10 match the enlarged AnchoredObject inline-reference flag.
Headless TextEditor body/cell selection and deletion use one source-addressable
U+FFFC atom; ownership and Undo remain in Turjan. Typelior checkpoint v28 persists
managed note IDs explicitly. Plain copy/paste retains only a literal object scalar,
without cloning note bodies or reference metadata. No clipboard access is performed
by the engine tests.

This completes the source/edit prerequisite only. The paginated view still rejects
note documents until generated marker geometry, note flow and editing contexts are
implemented; DOCX strict admission remains unchanged. No native note UI or complete
Word support is claimed. See ADR 104, the shared ROADMAP and QUALITY evidence.

## Note numbering / appearance policy (2026-12-09)

SDK 0.29 / writer 0.11 match the enlarged DocumentState and installed notes.h API.
Canonical settings and derived source-order decimal/Roman labels remain in Turjan;
reference appearance uses ordinary spans, with new superscript defaults isolated
from prose typing/replacement. Current/complete page contexts are required for page
restarts. The host persists nondefault policy via conditional v29 and translates
new DOCX diagnostic groups. Actual note paint/pagination, native note contexts,
body-marker/separator mapping and rich clipboard remain explicit roadmap gates.
No runtime dependency or new widget is introduced. See ADR 105 and QUALITY.

## Managed endnote component (2026-12-10)

SDK 0.30 / writer 0.12 share note source glyphs, original endnote paragraphs,
ordinary pagination and retained raster/PDF output. Source and installed suites
qualify real story clipping, independent note input/history and default separator
flow. No new recovery format/widget exists. Actual DOCX note parts remain the next
file gate; see the single ROADMAP, QUALITY and writer ADR 106.

## Shared footnote component (2026-12-10)

SDK 0.31 / writer 0.13 add job-local footer reservation over existing owned note
paragraphs and source references. The engine owns placement/continuation, while
the unchanged paged-view note input shares local selection and history across
views. Source/installed consumers rebuild together. No new recovery version,
SQLite schema, widget or dependency is introduced. Actual DOCX footnote/endnote
parts remain the next joint file gate; see ROADMAP, QUALITY and writer ADR 107.


## Managed DOCX notes (2026-12-10, SDK 0.32)

SDK 0.32 / writer 0.14 reuse canonical managed notes for strict DOCX parts, source marker styling and local input/history. Context menus offer Go to note/Return to note reference with copied positions and snapshot/widget guards. Optional markers use conditional v30 recovery; no SQLite schema changes. The actual target note-only derivative passes two strict cycles, while the original still rejects its header. See ADR 108, ROADMAP and QUALITY.


Scientific documents reuse typed engine MathNode boxes and offline linked-image geometry. docx_fonts owns standard font-alternative metadata, the host FontCatalog owns actual OS choice, and conditional checkpoint v36 retains it. No widget-specific formula/XML logic is added. See writer ADR 114 and the consolidated ROADMAP/QUALITY for scope and measured acceptance.


Margin sidebars reuse engine frame_layout for physical origins and bounded anchor-page convergence, with docx_drawing_color normalizing package theme appearance. Typelior owns conditional recovery v37 and qualification; the widget consumes retained geometry. See ADR 115 and the consolidated ROADMAP/QUALITY.

SDK 0.40 / writer 0.22 adds publication indexes and private worker paragraph measurement reuse. Typelior owns conditional v38 resource-sharing/paragraph recovery, independent phase/native timing harnesses and the private Word reference campaign. Widget paint equality includes canonical solid paragraph bands. Complete page flow remains; see ADR 116 and the shared ROADMAP/QUALITY for measured scope.


## Immediate typing qualification (2026-12-12)

Use matching engine 0.41 / writer 0.23 source or installed builds and rebuild
static consumers. `typelior-document-latency INPUT OUTPUT --campaign` measures
complete owned text events through two current views and paint flush, with
separate commit/layout/view timestamps and independent cold geometry checks.
`typelior --typing-probe INPUT OUTPUT` is available only in the native test build;
it requires a fresh output directory and uses its own automatic recovery database.
This path includes the actual host ribbon, style dock and status/selection work.
Original DOCX inputs are read-only; outputs belong under ignored build storage.
Run native tests serially after compilers finish. Physical input and compositor
time are outside these probes. See the shared ROADMAP and QUALITY for acceptance.


## Paragraph reference blocks (SDK 0.41)

Canonical revisions now share ParagraphRegistry blocks of 256 immutable paragraph
references. Inline writes detach one block; structural insertion/erasure remains
linear. Const iteration/indexing preserves source order, identities and ownership.
The registry is random access, not contiguous. Foreign admission still isolates
pre-existing mutable aliases. The adjacent paragraph_registry.h design documents
these public borrow/failure contracts. Checkpoint v38 and DOCX fields are unchanged.

## Cell-split latency path (2026-12-13)

The actual split command now preflights its detached candidate through the shared
LayoutSession, rather than shaping the complete document from scratch with a new
host font plan. Engine-owned exact measurements are reused privately; table/grid
validation and page placement remain complete. Only a successful candidate is
authored as one expected-revision command. No UI-owned cache or shadow model was
added. The explicit headless phase probe and owned native --split-probe distinguish
candidate work from post-OK current geometry/painting. ROADMAP and QUALITY record
the measured scope and remaining structural work.

## Selection-aware table appearance and affordances (2026-12-13)

fltk-writer owns current-page corner handles, inner selection gutters, outer plus
insertion seams and their pointer/paint behavior. Turjan++ retains canonical
cell/band ranges, shared-edge borders, per-cell shading and atomic history. The
Typelior design ribbon reuses those selections for direct line/weight/color/scope
and fill actions; detailed inherited style and pattern editing remains in the
existing private-draft dialog. There is no second table model or application
ribbon stylesheet. ROADMAP and QUALITY record the qualified interaction profile.

## Modeless table formatting
`src/table_toolbar.cpp` composes shared font/size/palette and SVG controls in fltk-utils ModelessPopup. A tracked borrowed source view, opening revision and structural range guard every command. `configure_table_context` wires writer's optional table_toolbar hook before its independent context-menu hook. Existing formatting/table commands perform the edit; there is no second selection/model. Native window lifetime/dismissal belongs to fltk-utils; source placement, preflight, DOCX and recovery belong to engine/writer/host respectively. See writer ADR 119 and the single ROADMAP.md.

## Word-reference corpus boundary
The 164 pinned LibreOffice import files are inputs, not behavioral authority.
The standalone tests/corpora/ooxmlimport campaign drives the installed headless
DOCX consumer, recording real failing compatibility targets separately from
ordinary diagnostic contracts. Four owned Word captures add an exact logical
main-story text oracle, with full semantics/layout/editing still unqualified.
The engine fixes OPC Default/Override resolution and w:t whitespace interpretation;
Typelior owns the inventory/harness, and no test corpus dependency enters the SDK.
Future DOCM/VBA-to-Lua work follows fltk-office-object-model/design.md and phase 7
of the single roadmap; no runtime/transpiler is delivered by the corpus harness.


## Engine checkout location

The active workspace keeps turjan-docengine, fltk-writer and Typelior as sibling
repositories under FLTK. The writer source default is ../turjan-docengine.
Installed consumers discover the engine in ../turjan-docengine/build/install-full
(or its explicit package DIR), independently of the widget SDK. Moving the engine
does not add an FLTK dependency to it or change the public model/ABI.

CMake caches/build trees contain absolute paths. The moved full engine build is
retained as build/full-before-fltk-move and build/full is configured fresh with
the same SDK inputs. Host, writer, DOCX, layout and viewport package caches are
reconfigured explicitly; do not make an old path appear valid through an alias.
The source-sibling configure check uses no engine-source override or dependency
download. Test data under tests/libreoffice-tests remains separate from build.
