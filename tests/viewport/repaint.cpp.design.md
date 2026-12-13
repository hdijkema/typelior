# Retained page and incremental repaint regression

This Windows display-dependent installed-package test creates a synthetic
multi-page document and a real double-buffered FLTK window. DamageWindow records
the actual FLTK clip at window paint time. The canvas is deliberately offset from
the window origin to catch incorrect local/absolute damage coordinates.

ready polls the real background session without dispatching GUI timeouts. This
allows deterministic inspection between model mutation and widget publication,
even if the worker has already finished. A forced pending exposure must reproduce
the preceding page pixel for pixel, while public layout/hit APIs reject old geometry.

A short first-line insertion must retain some RGB tiles, evict affected tiles,
and paint less than a quarter of the canvas area. An offscreen edit and idle poll
must schedule no canvas/window paint. compare_full captures the partial screen,
forces a complete canvas repaint and compares the resulting RGB rows exactly.
Wrapping, large replacement while scrolled near the document end (scroll clamp), paragraph changes, history, large glyphs and page
dimensions exercise old/new ink removal and changed page counts. A focused timer
blink must damage less than a twentieth of the canvas; selection/collapse also
must match a full paint. Output records observed area/cache values, not a general
latency or long-document performance claim.

check_selection samples the interior of actual logical selection boxes and requires
both themed background pixels and contrasting glyph interiors. Blue light/dark
accents exercise white text, and a custom pale accent exercises dark text. Palette
changes must preserve canonical layout and remain within the shared 16 MiB cache.
Selection clearing is compared against a full paint to catch colored residue.

All fonts are explicit checked-in test inputs. No native clipboard, user recovery
store, patient document or Word process is accessed. The caller supplies an explicit
capture prefix; light/dark/pale PNGs are written under the test build directory.
Failures are exceptions reported to stderr/CTest; deadline overruns fail the test.

## Table paint and exposure accounting

Partial paints are compared to forced full captures after table insertion, growing
a row with LF text, selecting a cell, removing the table and undoing. This catches
stale grid pixels separately from glyph damage. The existing large-font profile
also exercises conservative clipping/outline damage.

DamageWindow records ordinary paint area and separately child-driven paint area
when the window does not carry FL_DAMAGE_ALL. The blink assertion requires an
actual local paint and bounds its clip, while external OS exposure can repaint
the window independently. A regression that requests whole-window redraw on every
blink still fails because no qualifying local blink paint appears. Tests require
a Windows display and must not run concurrently with other native suites.

## Inserted row/column repaint

After cell text growth, the test inserts a row, compares partial/full output, undoes
and compares again, then repeats for a column. The latter changes every equal column
width and wraps cell text, exercising old grid removal, new text geometry and exact
restoration alongside retained raster tiles.

## Nested row growth/undo repaint

Inside the large-font outer fixture, an inner table and text increase parent row
height. Partial rendering must match a forced full paint before and after undoing
inner text/insertion. Canonical nested boxes share the existing grid damage path.

## Mixed-character painting

The reflow/history sequence now changes only a selected three-character prefix's
size while retaining a different default for its suffix. Existing partial/full
pixel equality, blink bounds and themed filled-selection checks therefore exercise
multiple shaped sizes within a line. No new custom renderer or UI style model is
introduced; the same cached glyph/font/size comparison governs invalidation.

## Appearance and fractional-DPI qualification

The fixture now changes color/highlight with unchanged glyph geometry, checks
actual red/yellow pixels, applies decorations/scripts and clears old paint. This
catches stale cache entries even when both partial and forced redraw would reuse
the same stale tile. Existing exact equality remains strict.

Failure diagnostics report the comparison's source line and write partial/full
PNGs under the explicit supplied artifact prefix. They exposed one black device
pixel outside a native caret stroke's dirty clip at 125% scale. The bounded filled
caret plus small damage fringe correct it. Tests continue to require local damage:
observed typing 2340/622336 logical pixels, retaining 2552640/2859840 RGB bytes.
These are fixture observations, not a general performance guarantee.

## Style-pane and raster qualification (2026-12-02)

Paint-only cases now include separate underline color and shadow/outline/emboss. Partial native repaint must equal a full repaint, detecting incomplete same_ink comparisons without requiring a new page layout model.

## Paragraph/architecture increment (2026-12-02)

A separate synthetic large-em shadow line switches from natural to exact-at-identical-height. Geometry must remain equal while actual cached pixels change; Undo restores the original pixels. This catches clipping-only cache retention independently of full redraw equality.

## LCD color qualification

ClearType black glyphs can contain isolated saturated RGB edge samples. The color
probe now counts connected 2x2 red/yellow areas in this large-glyph fixture, retaining
the existing positive authored-color/highlight thresholds and zero-after-clear
assertion. It also checks the actual cleared model color/highlight values. Failure
captures retain diagnostics. Partial/full pixel equality, damage/cache and actual
selection/theme tests remain unchanged. Eight isolated red fringes in an inspected
cleared capture motivated this test correction, not a production paint change.


## Sizing/appearance qualification

The table campaign compares partial/full paint after insertion, fill/pattern/border edits, a border-only update with unchanged LayoutCell boxes, Undo and readonly handle visibility. It caught the previously untracked 6-pixel corner handle; that handle now participates in transient overlay damage.


## Cell text orientation (SDK 0.15 / writer 0.1.9)

Direct cell paragraph flows retain horizontal glyph/cluster shaping and a canonical
quarter-turn frame. Projection drives ink, hit/selection/caret, navigation and PDF;
nested tables keep independent direction. Host Cell properties uses private drafts
and conditional v17 complete ID records. See engine CELL-TEXT-DIRECTION.md for
exact/auto measurement, inheritance, clipping and current qualification limits.


Rotation cases compare actual partial/full pixels for both directions and exact
row clipping. A native rotated selection also checks real themed paper and glyph
colors before returning to the original caret.

## Explicit scoped probes

The rotated-cell and nested-table cleanup probes call editor().select_all
explicitly to retain their cell-scoped purpose. Public widget Select All now means
the main document. Mixed document selection has its own native regression;
existing cell/pixel fixtures must not accidentally change what they qualify.

## Initial mixed-cell ink at a tile seam (2026-12-08)

A synthetic three-column table uses an 11 pt paragraph default and a 13 pt
character span in its first cell, including explicit breaks and wrapped text.
The preceding paragraph's spacing places the first baseline at logical page
pixel 768. Four neighboring scroll offsets exercise fractional native placement,
including a negative tile position. The test owns a read-only window and all
fonts; no supplied DOCX, user recovery or clipboard participates.

Each native PNG is compared against an untiled PageRenderer raster at the same
physical density. The first line's RGB ink sum must stay within 2%, allowing native
capture/antialias rounding without accepting clipped bottom strokes. The original
writer produces 419149/534044 ink units at 125% scale and fails this assertion;
fixing image dimensions alone still produces only 458970/534044. The complete
image-size plus raster-phase correction produces 533973/534044 in that position.
Artifacts use the explicit supplied prefix. Read-only prevents incidental OS
text input from changing this rendering fixture while its window is visible.

This extends the existing partial/full repaint, selections, overlays and cache
bounds checks. It qualifies the actual Windows display used by the campaign,
not all monitors, DPI transitions, platforms or full Word visual compatibility.


## Immediate input refinement (SDK 0.41)

Local edits now retain complete tile allocations and repair dirty physical
strips. The test expects retained byte count rather than whole-tile eviction.
Partial/fresh comparisons explicitly invalidate tile storage by a reversible zoom
change, restore zoom/scroll and capture owned canvas pixels, so equality cannot
pass merely by reusing the same stale tile in both renders. General callback edits
retain the independent pending/stale-hit rejection control.
