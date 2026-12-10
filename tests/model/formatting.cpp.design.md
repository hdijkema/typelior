# Paragraph formatting policy qualification

Synthetic core-only tests exercise the same formatting.cpp used by the application.
They verify half-open and reversed paragraph targeting, independent mixed values
across three paragraphs (including disagreement followed by agreement), selected
patch application and exclusions, text/bookmark/other-view preservation and atomic
undo. Invalid changes publish nothing; an empty patch creates no revision.

Named presets retain origin/name and preserve individual explicit page breaks.
Relative indent clamps are no-op at zero. Dot/comma/negative point values roundtrip;
malformed, nonfinite and overflowing values reject. Cell formatting works while
cross-cell and intervening table ranges reject. Checkpoint import retains resolved
styles. This is whole-paragraph formatting, not mixed character-style support.

No display, physical keyboard, fonts, clipboard, files or recovery store is used.
The executable links only the installed or source turjan::core target and the app's
formatting source. Actual native choices/gallery/modal dialog are in app smoke.

## Shared Paragraph dialog (2026-12-02)

Additional synthetic cases verify target-wide tab/page-break patches, independent mixed absence across excluded targets, exact Undo, explicit false/empty values and failed cell-break rollback. Existing tests retain half-open/reversed targets, point parsing and text/bookmark/window preservation. Actual dialog lifetimes/cancellation are exercised in host native smoke.

## Direct outdent editing (2026-12-08)

The fixture applies left=-142 and right=-284 through the normal paragraph patch. Outdent at that imported bound is a snapshot no-op; indent adds 240 to become 98, and Undo restores both the signed and original states. Existing formatting tests continue afterward.

Negative before-spacing retains the invalid-patch/atomic rollback check now that signed side indents are admitted.

## Contextual mixed/direct edits (2026-12-09)

A normal paragraph patch sets true across touched paragraphs, verifies mixed aggregation with an untouched paragraph, sets explicit false and undoes both edits. Existing invalid-before-spacing and empty-patch assertions remain.


## Host note formatting regression (2026-12-10)

Both note kinds exercise local half-open/reversed targets, paragraph alignment/spacing and Undo. The following paragraph, main text and the other note stay excluded. A range crossing notes rejects. The original implementation fails with Unsupported formatting story before the admission correction.
