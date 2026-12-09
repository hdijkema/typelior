# Explicit synthetic application UI workflow

Application::run_smoke is the existing real-widget fixture moved out of main.cpp.
It owns stage diagnostics, semantic control lookup and explicit synthetic event
dispatch. Native test-support builds install NativeEvents for this call only;
normal startup never calls it. Test documents, optional captures and preferences
remain synthetic/isolated; no user recovery store or OS clipboard is opened.

The sequence invokes actual command/ribbon, chooser, modal, style/table/dock and
shared-window paths, validates canonical effects/history and closes its owned
windows. Paragraph probes cover all six line-spacing choices, cm/comma input,
native tabs and OptionalNumber values, private child/parent Cancel and Undo.
Font, style-list and existing interface regressions remain intact. Screenshot
paths are explicit and optional. Timers borrowing stack probes are removed before
their bindings expire. A failed stage reports synthetic selection positions/length.

The private Application declaration is shared through application.h; this file
does not define another controller or document. The qualified app target still
links diagnostic CLI implementations. These synthetic tests do not establish
physical keyboard/IME/focus/accessibility or Word-equivalence behavior.

## Dutch dialog boundary

The fixture selects the real built-in nl catalog, asserts UTF-8 accented messages,
menu/ribbon reload and compact native dialog sizes, then opens Font and Paragraph
in each palette. Both native pages are shown/captured; inactive page selection
colors must equal their chrome backgrounds. Translated Annuleren is invoked through
the actual widget callback. Invalid language selection preserves the current catalog.
Switching back to English must preserve snapshot, current layout and selection
positions. Synthetic mode never reads or writes host language preferences.

The language boundary also checks every actual built-in preset key/name pair and
retains custom/renamed names that match unrelated GUI IDs.

## Paragraph pagination (2026-12-03)

The real Paragraph modal smoke sets all three flow controls and verifies authored state after OK and unchanged snapshot after Cancel. Existing themes, point/centimeter edits, nested Tabs and Undo remain covered.

## Ribbon refresh and table band removal

The fixture calls the separate actual-gallery regression before Paragraph checks.
Table-tools callbacks now exercise row and column deletion, reduced cell geometry,
exact caret/geometry restoration on Undo, and a read-only wrapper rejection.
Existing nested/whole-table insertion, deletion and history probes remain.

## Preferred table widths (2026-12-04)

After synthetic table creation the fixture calls test_table_resizing, which drives
the actual canvas rather than a second geometry implementation. Existing row/column,
nested table and theme/style checks remain intact.

## Structural tables (2026-12-04)

The smoke sequence now invokes test_table_selection after separator resizing and before table growth. Its synthetic table/windows exercise the structural menus and modal properties without accessing native clipboard or user persistence.

## Shared palette boundary (2026-12-04)

Theme assertions now require the shared Office (#0f6cbd) and dark (#264f78)
selection accents rather than removed Typelior-only colors. Native shared-window,
text selection and light/dark dialog checks otherwise retain their contract.

## Table ribbon visual inspection

Optional captures additionally inspect Dutch light/dark Table tools and a 600px
compact layout. Restore language/theme/window geometry after capture before later
editing checks. The ordinary smoke still exercises the same full table selection,
band/delete/merge/split/properties/history commands. Captures use only test-owned
windows and synthetic documents; user preferences/storage/clipboard are untouched.

## Word reference refinement (2026-12-04)

Row/column/table deletion now invokes the actual new native menu item callbacks, then checks canonical topology and Undo as before. Existing optional Dutch/light/dark/narrow captures inspect the reference hierarchy and new original SVGs. No user windows, storage or clipboard are touched.

## Table flow and insertion increment (2026-12-05)

Run the reusable insertion workflow before existing table interaction campaign; no user clipboard/recovery participates.

## Contextual design and native icons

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

## System-font campaign diagnostics

The stage log now includes elapsed time from smoke entry, allowing cumulative dialog/font/table duration to be distinguished from a stuck operation. Stage names and assertions are preserved; normal interactive startup does not invoke this fixture.

## Dutch color popups and outside cancellation

The existing ColorProbe records whether it opens the text or highlight control
in Dutch. It inspects actual palette children for translated contrast and palette
headings, captures the real popup when requested, and cancels by a scoped synthetic
outside press. The surrounding language/dialog contract still requires identical
document snapshot, layout and selection. English swatch commit, dark cancellation
and all existing dialog workflows remain in the same fixture.

## Actual mark command and signed dialog (2026-12-08)

The shared-window probe invokes the actual Home pilcrow callback, verifies menu binding/check and view-local state, opens a shared window inheriting the preference, then turns it off in all windows without changing source/layout identities. DialogProbe adds a signed-indent mode that enters negative cm values and verifies exact Twips through accepted formatting and Undo. Input is confined to the synthetic test application; physical OS shortcut dispatch is not claimed.

## Actual contextual checkbox (2026-12-09)

DialogProbe finds the actual tri-state checkbox and exercises on and explicit off through accepted Paragraph formatting. Existing Cancel and Undo checks surround each probe, with the signed-indent mode testing false. No physical input/user recovery is involved.


## Expanded gallery prerequisite after list controls

The full-gallery popup probe explicitly widens the test-owned window to at least
1400 logical pixels and lays out the ribbon before opening the expander. Its
contract requires an expanded Styles group; the narrower default may legitimately
fold it when the real Paragraph group gains list buttons. Existing narrow-width
responsive tests still run separately. No production popup/visibility guard is
removed and no normal startup geometry is changed.
