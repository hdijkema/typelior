# Floating units: shared foundation and delivery plan

Updated 2026-12-07. Model foundation delivered; floating layout and native UI are
not yet delivered. This distinction is essential: current layout_document still
explicitly rejects anchored objects instead of silently omitting their content.

## Existing authority, reused

AnchoredObject already identifies a stable collapsed bookmark and FrameGeometry
(x/y offsets, width/height in twips, none/square wrap and z_order). Images retain
immutable decoded pixels. A text frame owns a Story of ordinary paragraphs and
tables; linked text frames share that story. Existing validation catches ownership
cycles. Existing host checkpoints already store all these values.

```mermaid
flowchart LR
    A[Collapsed bookmark] --> B[AnchoredObject and FrameGeometry]
    B --> C[Immutable image pixels]
    B --> D[Text-frame Story]
    D --> E[Paragraphs and tables]
    F[set_object_placement] --> G[Private candidate validation]
    G --> H[Atomic snapshot and history]
    H --> I[Existing checkpoint codec]
    H -. pending .-> J[Common object placement and text exclusion]
    J -. pending .-> K[Shared PDF, paint and hit geometry]
```

SDK 0.19.3 adds Edit::set_object_placement(id,anchor,geometry) for images and text
frames. It reuses existing anchor/geometry/structure validation, preserves content,
pixel resources and linked-flow identities, and does not add a new object hierarchy
or duplicated table model. A table-containing frame is one useful canonical case;
it is not a claim that every Word floating table is serialized as a text box.

The command constructs and validates a private candidate before replacing the edit
draft. Even callers catching invalid proposals inside Document::edit retain the
previous valid draft. Identical placement is a no-op; one history step restores
anchor and geometry together. Footnotes reject this command because their placement
belongs to note flow. No public type layout or checkpoint version changes.

## Ordered increments

1. Canonical placement and persistence.
   - [x] Reuse FrameGeometry/anchored ownership for images, text and table-containing frames.
   - [x] Add atomic reanchor/move/resize/wrap/z-order command with no-op and cycle validation.
   - [x] Qualify immutable pixels/content/linked IDs, Undo/Redo, caught failures and recovery.
2. Common physical placement and text flow.
   - [ ] Resolve actual anchor paragraph geometry and page/margin/paragraph reference frames.
   - [ ] Specify move-with-text, fixed-page placement, distances to text and overlap policy.
   - [ ] Start with a bounded top/bottom exclusion profile, then shared square exclusion intervals.
   - [ ] Define deterministic page overflow/anchor reflow behavior without unbounded layout loops.
3. Table content within floating placement.
   - [ ] Reuse existing table measurement, cell ownership, borders and inner hit geometry.
   - [ ] Define fitting/oversized floating tables, fragmentation, repeat headers and nested limits.
   - [ ] Keep ordinary in-flow table ordering and identities stable through float/unfloat edits.
4. Display and native editing.
   - [ ] Share object geometry between PDF, painting, hit testing, selection and local damage.
   - [ ] Add host controls and reusable writer selection/move/resize interactions; one Undo per drag.
   - [ ] Qualify keyboard, contextual actions, independent views and physical input/DPI.
5. Word exchange and reference gates.
   - [x] Cache and qualify the first pinned external floating-table DOCX package.
   - [ ] Map drawings/text boxes through Word anchors and floating tables through w:tblpPr.
   - [ ] Preserve relative positioning, text distances and non-overlap semantics in DOCX roundtrip.
   - [ ] Compare source, geometry and PDF output with owned, qualified Word captures.

The top/bottom profile is a planned next increment, not a current Wrap enum value.
FrameGeometry currently uses paragraph-content-origin offsets only. Importing
Word page/margin references or text distances requires an explicit model/codec
extension rather than pretending those values are already represented.

## First external cases

The three pinned LibreOffice files in tests/corpora cover cell default margins,
preferred width and floating placement. The floating fixture has w:tblpPr with
text-relative vertical anchoring, distances of 142 twips and tblOverlap=never.
Those observed OOXML properties establish useful future requirements. Current
qualification checks bytes/package/XML properties only; it does not call Turjan++
as a DOCX importer and does not validate Word visual equivalence.

Tables must retain their canonical structure and direct table-specific export
semantics. A frame cannot be substituted for an image of a table, and a Word
floating table cannot simply be rewritten as a text box and called equivalent.
The selected native representation is subject to the actual import/export profile.

## Ownership, performance and verification

Turjan++ owns authored placement and future layout. Writer consumes shared geometry
and owns interaction; Typelior owns commands/dialogs, recovery and corpus equipment.
The candidate graph copies metadata and shares immutable paragraphs/pixels. This
simple validation path is for accepted edits, not a revision per mouse movement.
Future drag preview must remain private and publish one final validated edit.
Large-document performance has not been newly qualified.

See QUALITY.md for focused source/installed/recovery/corpus results and writer
ADR 092 for the Make or Reuse Open Source decision. Full floating support and
DOCX read/write remain open.
