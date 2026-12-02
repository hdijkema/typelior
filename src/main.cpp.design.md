# Typelior application ownership and workflows

Application owns one canonical Document, one main FLTK window, host Presentation
and an optional RecoveryStore. The window owns its heap widgets. Borrowed pointers
refer to the central Fl_Paged_Writer_View, toolbar buttons, menus and status bar.
ExtraWindow owns another native window whose page widget shares the same
LayoutSession/Document/history. Closing an extra window releases it to FLTK's
deferred deletion and resets the active-view pointer safely. No app text sidecar
or alternate layout exists.

Normal startup restores LOCALAPPDATA/Typelior/recovery/document.sqlite or starts
with an empty paragraph. FLTK environment/argv UTF-8 becomes a native Unicode
filesystem path. RecoveryStore captures complete revisions in the background;
a scoped status timer reports durable progress/errors. Close flushes before hiding
all windows and leaves the UI open if storage fails. The store is plaintext SQLite;
DOCX/save-as and multiple persistent documents are later workflows.

The central canvas edits text directly. Reused fltk-toolbar buttons and menu
commands provide undo/redo, cut/copy/paste, selection, selected-character font
family/size/B/I and paragraph alignment. Toolbar command bindings leave callback user_data
for the Application context rather than overloading it with an integer command.
Commands use the active view and Document::edit/history. Only the affected authored
style group's provenance becomes direct; character spans retain resolved values. Button states derive from current style;
UI font and workspace changes never alter authored typography.

Alignment now applies left/center/right/justified to every body paragraph touched
by the active selection in one atomic transaction. selected_paragraphs follows body
block order, handles reversed ranges and excludes an ending paragraph when its
endpoint is byte zero; a caret targets its own paragraph. Crossing a table rejects
before mutation. Target IDs are sorted for binary membership checks during the
snapshot paragraph traversal. Character-format controls query actual selected spans
or pending typing style. Alignment and character values expose effective/mixed
selection state. Menu shortcuts are Ctrl+L/E/R/J.

Presentation applies compiled light/dark fltk-css to all windows. retranslate copies
host-provided label/menu strings into existing widgets and updates pending-layout
messages. The callback can wrap gettext; full catalogs/runtime distribution are not
bundled. Label collection recurses into toolbar chrome and skips page internals.
Connection disconnects before its Application context disappears. All widget/model
commands stay on the GUI thread; layout/storage workers receive immutable data.

--smoke bypasses default recovery and seeds synthetic multi-page content. It checks
commands, the actual Bold toolbar callback/font, shared extra-window layout,
theme/layout identity, temporary label translation and deferred window deletion.
It also invokes actual alignment buttons, verifies multiple/reversed/boundary
paragraph targets and atomic undo, and checks centered canonical line geometry.
Native-test builds optionally capture PNG and expose --recovery-smoke with an
explicit test path. The restart test uses that path twice and independently checks
transaction interruption/reopen. Production startup never seeds demo paragraphs.
When an explicit smoke screenshot path is supplied, the dark theme is captured
at that path plus .dark.png before restoring light; the requested path captures
the final light theme. Native scrollbar colors can thus be inspected in both.

Current limits are recorded in writer/docs/EDITING.md: plain clipboard, incomplete
platform IME/clipboard qualification, no linked stylesheet/decorations or DOCX IO.
The shell uses the reusable fltk-ribbon with native/CSS toolbar controls.

## Initial table workflow

Insert/Table (Ctrl+Shift+T) opens an ordinary modal FLTK dialog with translated,
copied labels and integer Rows/Columns fields. from_chars validates 1..16 each;
cancel/Escape closes without a document edit. This uses existing controls, not a
new reusable widget. Application::insert_table delegates to the active paged view
and focuses it; Table/Delete table delegates reversible canonical removal.

selected_paragraphs accepts either body or one table-cell story, preserving
selection endpoint exclusion and atomic alignment behavior. Cross-story formatting
rejects; character formatting follows exact selected graphemes or future typing.
The synthetic smoke inserts/fills a 2x2 table, centers its last cell, checks canonical
boxes and removes/undoes the table with caret/content assertions. Optional final
light capture includes it. The earlier dark capture precedes this insertion.
Normal startup never seeds a sample table or bypasses the recovery policy.

## Native ribbon integration

The old one-row toolbar is replaced by independent fltk-ribbon Group/Page/Ribbon
composition. Home groups history, clipboard, selected-character font controls
and alignment. Insert provides table insertion; View supplies zoom/window/theme
commands. Table tools is available only for a cell caret. It retains controls
while unavailable, with no document-specific logic in the component.

command_buttons_ maps ordinary native/SvgButton callbacks to the same execute
commands as menus/shortcuts. Status resolves the active view's canonical paragraph,
history flags and story role, updates checked/enabled values and contextual page
availability. Menus and ribbon share zoom/window/theme commands as well. Undo/redo
return focus to the editor. Unsupported image/review commands are not simulated.

layout_chrome responds to collapse/expand by moving/resizing the editor only when
its bounds changed, then resets native window resize anchors. Page switching does
not resize an unchanged editor. Ctrl+F1 collapses/expands; F6 focuses native tabs.
Minimum window size is 600x450, with native ribbon group overflow scrolling.
Presentation applies light/dark CSS to native tabs/groups; factory-copied labels
join existing runtime translation, while dynamic font status stays outside label IDs.

The smoke asserts no authored revision from ribbon geometry, translated Home/Undo,
table-context activation/removal and real Delete table button callback/undo. Optional
captures include light, dark and 600-pixel-width overflow with a revealed alignment
button. App/tests use isolated synthetic data and do not read normal user recovery.
Character formatting is backed by canonical Turjan spans; controls alone are not
evidence of broader unsupported engine features. Context selection is offered without automatically stealing the
current page on every cell entry.

## Table tools: insert rows and columns

Rows/Columns groups provide Insert above/below and Insert left/right. Table menu
items map to the same execute commands. Those call the active view's headless
wrappers and return focus to the editor. Status enables them only inside a cell;
the core additionally validates dimension/index bounds. No action replaces selected
text or rewrites existing cell IDs. Each insertion and new-cell typing can be undone
independently.

The actual app smoke invokes all four ribbon callbacks, checks new dimensions,
types in the new cell, undoes text and structure, and requires the original caret
and four-cell geometry. Optional table-tools capture shows the contextual groups.
Nested tables, row/column deletion, merges and authored column widths remain open.

## Nested table workflow

Insert/Table is enabled for a collapsed body or cell selection. The same dimensions
dialog/helper inserts inside the active story. Table tools continues following the
nearest owning table, so inner row/column/delete commands do not target its parent.
The smoke inserts an inner 1x2 table, types, checks six canonical rectangles, deletes
only the inner owner and undoes removal/text/insertion back to the parent caret.
Optional .nested.png captures the actual nested viewport before undo. No stored
field or SQLite payload version changes; existing topology already represented it.

## Functional Home font/style/paragraph controls

Home now contains native Fl_Choice font selection, an editable Fl_Input_Choice size,
B/I and relative size commands, alignment/indent controls, a paragraph dialog and
six style presets (Normal, Heading 1/2, Title, Subtitle, Quote). Three gallery
buttons expose common presets. All Home groups fit the initial 1100-pixel window;
the existing native horizontal overflow handles narrow windows. Reuse ordinary
controls and Group::add_control; no new widget subclass or command framework.

format_range uses the active shared view's live selection. formatting/choose_style
call the shared headless policy and return focus to that editor. Existing B/I now
apply uniformly across touched paragraphs (mixed toggles to on); relative font sizes
and indents retain individual values. Font size accepts dot/comma and 1..200 pt.
Family choices are backed by twelve actual bundled faces, not simulated UI names.

Status resolves each property's common/mixed state across the complete paragraph
target range. Mixed size/family/style values are blank; unsupported common font/
preset names are also blank with explicit tooltip wording. Mixed B/I is unpressed
with an explanatory tooltip and status indication. Updating controls never invokes
their authored callback. A focused dirty size input is left alone by polling; typed
input commits on Enter and menu choice commits immediately. Internal native callback
behavior was checked against FLTK release-1.4.5 Fl_Input_Choice.cxx. Typed values
are normalized only after commitment. Programmatic select requires an explicit
host selection refresh; native mouse/key paths already notify the host.

The former paragraph_settings_dialog is now replaced by edit_style_properties
in paragraph selection mode. Shared native controls edit alignment, before/after,
side/special indents, page-break and nested tabs with live preview. Blank mixed
fields preserve targets. Validated OK publishes one atomic layout command. Negative first-line (hanging) indents are valid;
spacing/side indents must be nonnegative. Existing layout width/overflow errors remain
separate from semantic property validation. Character-run formatting is not added.

Preset names remain persisted English semantic labels; dropdown/gallery captions
and copied tooltips participate in tr() refresh. Theme changes reapply readable
toggle colors and gallery preview font weight/size without touching the document.
Presets are resolved copies, not live inherited definitions or automatic next-style
rules. The footer explicitly describes paragraph scope rather than implying word-only
formatting. Programmatic/source diagnostics still use the same command authority.

Smoke tests invoke font/size/gallery callbacks, exact Sans face selection, decimal
normalization, mixed size/B state, pending-input preservation, translated dropdown/
gallery captions, indent and actual modal Cancel/Apply. Capture mode additionally
creates a synthetic styled example and real PDF using all three families; it waits
for current geometry before programmatic selection and refreshes Home state for
the final title caret. Normal startup never seeds this sample or touches test paths.

## Reusable ribbon foundation (2026-11-30)

Home now uses measured Group/Column composition rather than application pixel
positions between groups. Native row groups retain the paired font/size fields
and alignment controls. Clipboard uses a SplitButton whose main Paste and native
menu alternative both reach the existing plain-text paste command. Its menu text
is refreshed through tr(), independently of the menu bar. Paragraph has an optional
caption launcher for the same settings command. Styles uses a native-button Gallery
plus the existing six-preset choice; checked values still come from the document.

Action buttons reuse Fl_Css_Widget<SvgButton> with the app-owned stylesheet, class
ribbon and optional bold/italic class. Presentation precedes windows in declaration
order so it outlives borrowing widgets. Icon bindings retain immutable generated
markup, button and logical size; theme regenerates foreground copies without
changing authored document state. SVG provenance/hashes/license are local resources.

Responsive priorities compact Styles, Paragraph, Font and then Clipboard. The same
font controls can move into a library-owned modal panel; callbacks still target the
active writer and canonical formatting module. A synthetic smoke probe narrows
Home, opens Font, invokes its actual choice callback, undoes the edit and checks
wide restoration. Optional capture records the actual panel. No model/checkpoint/
SQLite schema or engine API changes. Modeless outside-click panel dismissal, richer
preview tiles/key tips and complete Office appearance remain later UI work.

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

## Selected letters/words and typing attributes

format_values overlays TextEditor::character_format on paragraph-scope layout/name
queries. Family/size/B/I controls now use exact selected graphemes; without selection
they set the active editor's pending typing style. Paragraph dialog/alignment/indent
remain paragraph commands. Mixed values clear independently. Character/paragraph
patches are kept separate so one control produces one authored undo entry. A+/A-
use a common size, or first selected style for mixed sizes, and unify the selection
within the existing 1..200 pt UI range. Style presets still target whole paragraphs
and reset direct spans; choosing one and undo/redo clear obsolete local typing state.

Status/tooltips/footer describe these scopes. A pending field edit still survives
polling. Smoke tests invoke actual word/letter B/I callbacks, retain untouched
neighbors/text, check multiple shaped faces, undo exact spans, exercise partial
multi-paragraph family/size changes and mixed state, and type after choosing a font
in the compact panel. Optional capture additionally formats cafe inside the Unicode
line and writes .characters.png with the actual selected word, plus production PDF.
Normal startup never seeds samples or uses test paths. Three bundled families remain
the current catalog; system-font browsing, underline/colors, linked styles and a
pending-font-specific caret height remain later work.

## Managed styles, SDK 0.3

Format/Styles and the Styles caption launcher open the private style dialog. manage_styles captures revision/range, commits definition save/remove plus optional paragraph apply atomically, and clears pending typing state. Gallery preset keys remain stable across rename; labels and previews resolve current definitions. Preview metadata is cached by the definition vector, so ordinary typing/status polling does not redraw gallery samples. Native smoke covers manager cancellation/light/dark, create/apply, rename/size update, delete preserving ink and exact undo.

## Style Format-menu qualification

Synthetic manager smoke invokes actual Font/Paragraph/Tabs menu entries and their
child controls. Font Cancel is reopened to verify no leaked group changes, and
outer Cancel discards accepted child drafts. Apply/save checks inherited bold versus
explicit italic false, spacing and sorted tab stops survive independent group edits.
Optional child light/dark captures show actual tri-state rendering. The generic
checkbox comes from fltk-css, not application-specific document logic.

## Current geometry in smoke

wait_layout now requires both a current LayoutSession result and the view sharing
that result, so the retained previous page cannot satisfy a pending-layout wait.
The theme check captures a nonnull current snapshot/result pair and reports before/
document/result revisions on identity failures. It still rejects authored changes
or recomputation during UI-only theme/window actions; no sleep masks a failed check.

## Installed-family command preparation

Home uses the same full font_families catalog as style dialogs. Normal startup
ensures recovered used fonts before creating LayoutSession. For selected characters
or caret typing, a private checkpoint/TextEditor receives the proposed patch first,
including the active selection and pending insertion values. ensure checks actual
resulting resources before the real editor command. Preset and style-definition
commands similarly validate a private candidate. sync_font_resources updates the
existing session only when the catalog generation changed; views/history survive.

Normal startup enables Windows discovery; --smoke and explicit recovery fixtures
pin bundled fonts. --system-font-smoke explicitly enables discovery over synthetic
state, invokes actual Home selection and asserts exact Arial face identity.
--font-probe OUTPUT runs the dedicated font fixture before Application creation.
These modes never open the user's default recovery. Optional captures include
actual style main/children and system-font document/PDF output.

The main style probe now uses Modify style, real OK/apply-checkbox semantics and
direct size controls after child edits; this proves direct and nested draft paths
compose. All canonical authoring still uses captured revisions/one atomic command.

## Actual missing-style controls

The OS-enabled synthetic app smoke now also selects Century where installed and
invokes the real B/I Home callbacks, activating Bold before switching family to
reproduce the reported failure. It asserts authored family/B/I and exact
resolved resource identity. Optional .synthetic-font.png/.pdf captures show the
actual document. Real-face Arial checks remain, so fallback does not silently
replace real designs. The dedicated font probe always tests forced fallback over
pinned regular outlines, independently of optional Century installation.

## Reusable font control and actual popup workflow

Home owns a Fl_Font_Chooser configured by the host adapter, retaining original
catalog indexes/selected-character command semantics. Programmatic status updates
remain silent; only confirmed menu/input actions author. Source smoke now searches
and confirms the actual Home popup rather than assigning its first family choice.
Light/dark cancellation checks both snapshot and font generation unchanged.
Nested Font popup tests require the parent style modal to remain intact. Timed
probes wait for native readiness and operate real search/Enter/Escape handlers.
Optional .font-chooser[-dark].png captures show canonical row previews, including
the actual installed catalog in --system-font-smoke. No default recovery is opened.

Flag-driven paragraph/table dialog waits are bounded to 50 ms, as in the chooser,
so timer/host callbacks need no subsequent physical input message to finish. Native
events still wake immediately; the timeout does not impose a drawing/input delay.

## Consistent launcher and hover adoption

Paragraph and Styles use CSS-wrapped fltk_ribbon::DialogLauncher instead of Unicode
arrow/ellipsis labels. Their original command/manager callbacks, enablement and
tooltips remain; the ribbon owns the heap widgets. Section typography is owned by
fltk-ribbon, not duplicated in the app.

The synthetic FontPopupProbe moves through a visible unselected row using scoped
native event coordinates, checks unchanged candidate state and captures its hover
in both palettes. Existing cancel/commit snapshot and font-generation checks remain.
This changes test UI feedback only; it adds no live document-preview-on-hover.

## Compact Font group and appearance

Startup explicitly selects CSS's flat native scheme. The smaller ribbon band uses
28-pixel composed font/paragraph controls and aligned captions. Font supplies real
B/I/U, underline menu, strike, super/sub, case menu, clear, font/highlight palettes,
native custom-color chooser, last-color swatches and a shared Font settings dialog.

Only confirmed choices submit canonical property patches. Case is enabled for
selected text and preserves styled pieces after Unicode byte-width changes. Clear
uses paragraph bases; caret formatting remains local until insertion. Private font
candidate validation copies every character property before live publication.
Font selection mode uses keep-existing/mixed semantics; Cancel publishes nothing.

Smoke invokes actual U/strike/colors/script callbacks, verifies selected state and
five exact history reversals, then direct Font OK/Cancel. Optional captures and all
recovery tests use synthetic explicit paths. Advanced Word effects/menu/typography
and accessibility parity remain open. No Anathrion custom marker/menu hooks are
implemented by this UI work.

## Callback lifetime and smoke diagnostics

An extra view is registered before showing its window. Its change callback accepts
only a registered, visible source. Closing clears the view callback, restores the
primary active editor and removes ownership before deferred native destruction.
The synthetic smoke invokes a closing view notification to check that it cannot
reactivate the released editor.

Smoke command failures propagate to stderr with the current workflow stage instead
of opening a blocking alert. Production errors retain translated native alerts.
Stage output also locates timeouts in nested UI fixtures. Application status polling
uses add_timeout after each observation rather than catching up missed intervals;
status observes current state and does not need a periodic clock.

The paragraph-dialog timer probe retries until its own modal is ready. A single
early timer notification can occur during native show; consuming it before the
dialog exists would leave the fixture waiting for physical input. The caller
removes any pending retry before the probe's stack context is destroyed.

## Consistent native dropdown styling

ribbon_menu creates a CSS wrapper around Fl_Menu_Button, with the same ribbon
button class and zero content insets for its native label/arrow layout. Paste,
underline, highlight and text-color splits adopt that actual menu through the
ribbon's two-control constructor. Native menu selection/cancellation is unchanged.
The Aa menu has 40 logical pixels, leaving a separate text/arrow area; it remains
disabled without selected text. Grow/shrink fit alongside without overlap.
Font/size fields retain native editing and chooser behavior; their shared component
styling supplies one frame and matching arrow dimensions. No document/storage change.

## Reusable color palettes

Home split arrows are CSS wrappers around fltk_colorchooser::Button, preserving
native arrow drawing and the common ribbon rules. The widget owns popup/editor
interaction and returns explicit RGB/automatic only after confirmation. apply_color
updates host last-color swatches and submits the existing canonical character patch;
cancel/browse never reaches it. Status projects current selected ink/highlight into
the palette control independently of last-used action colors. Highlighter contrast
uses the common selected ink, falling back to automatic black when mixed.

Actual smoke opens both palettes, chooses red/yellow through real swatches, cancels
both in dark mode and verifies canonical snapshot unchanged. Optional light/dark
captures use explicit synthetic output paths. Engine/checkpoint/SQLite are unchanged.

## Modal dropdown regression integration

Home and both style dialogs share configure_font_sizes. Synthetic style probes
require actual Fl_Input_Choice controls with nonempty native menus, exercise a
native picked-item callback, enter a decimal-comma value and retain final canonical
size/cancel/history checks. Component tests independently check modal ownership
and native Windows stacking; application captures alone do not prove occlusion.

## Font tab and effect delivery (2026-12-01)

Selection queries, Font draft construction and both validation/actual TextEditor
commands project every new property. The Font workflow preserves the separate marker
value. Synthetic probes traverse native tab groups, exercise visible face/point lists
and color controls, reject a Highlight field, verify all four exclusion pairs and check
the resulting canonical properties plus Cancel/undo. The compact style-manager Font row
continues using its ordinary dropdowns.

## Styles pane and stable-key actions (2026-12-02)

The window owns a fltk_dock::Host whose center is the existing writer view. The
right styles panel initially stays closed. Its native resize hook calls the
StylePane controller's layout; hide/float/redock reuse the same widgets. Controller
destruction precedes Host destruction, and pending style-command timers are removed.
The Styles group launcher and View/Styles pane open this panel. Format/Styles keeps
the full private Modify style dialog.

refresh_style_pane computes usage from authored body/nested-cell order once per
document revision, merges virtual presets with actual definitions and resolves
canonical effective samples. It retries controller metadata refresh after modals.
Context hooks queue StyleCommand/key pairs. style_action handles native name input,
private validation/font loading and captured-revision edits. Update captures the
current insertion style and paragraph layout; explicit optional values remain
explicit. Three-state inheritance is not inferred by equality to the current base.
Select next use navigates a single actual range. Dependent/preset Delete is guarded.

Gallery visibility is separate session UI state. A custom tile and callback binding
remain allocated after removal/deletion, allowing Undo to restore the same tile.
The host label registry excludes dynamic list rows. Floating panels receive theme
application explicitly. New smoke stages cover menu cancel, apply/update/modify,
gallery membership, usage navigation and delete/undo, plus owner-close of a floating
pane. Rendering/recovery remain owned by their existing modules.

## Table interaction and window placement (2026-12-02)

Native window callbacks ignore FL_REASON_CANCELLED, so Escape cannot close primary/shared editing windows; menu/dialog cancellation stays native. Normal startup alone opens USER_L preferences in vendor hdijkema/application Typelior and restores the main rectangle via fltk-utils. After show it reapplies saved maximization. Accepted close saves placement after successful recovery flush; errors keep the app open. Smoke/recovery-smoke never access normal UI preferences.

## Book character typography (2026-12-02)

format_values, validation and character command routing forward all five book typography fields. Direct Font uses the same private style-property draft. Smoke opens the actual Advanced page, sets values, checks canonical acceptance and private Cancel in both themes; native cross-window typing is qualified separately.

## Shared Paragraph dialog (2026-12-02)

Application::paragraph_dialog now builds a private style-property draft from mixed paragraph values and representative caret font data, then routes only the accepted layout patch. The old paragraph_settings_dialog is removed. Direct paragraph detection includes tabs/page_break_before. Actual smoke edits native controls/nested Tabs, captures both themes, verifies parent Cancel, accepted values, and Undo. Style child Cancel is also checked against its parent draft.
## Automated fixture input

Only smoke runs compiled with native test support install tests/ui/native_events.h.
Native OS input cannot alter the synthetic document or dismiss test popups while
the user switches applications. smoke_event explicitly injects expected FLTK input,
including Escape; dialog probes use their native widget handle/callback paths.
The authorization is consumed before nested popup loops. Normal application startup
keeps its original dispatcher. Callback history counts and selection/length failure
diagnostics make future test failures actionable without exposing user data.
