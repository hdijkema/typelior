# Basic paragraph layout and geometry scenarios

All inputs are synthetic and use public installed fltk-writer::layout APIs. The
root Liberation Serif file is SHA256-pinned. Renamed ASCII-only test fonts expose
real ordered fallback and an authored fi ligature with/without GDEF caret data.

Scenarios validate logical byte coverage, physical line/page bounds, repeated full
geometry equality and equality after edit/undo, hit stops at grapheme boundaries,
reversed selection, combining marks, soft/trailing empty lines, LTR custom tabs,
before/after spacing, hanging indents, center/right alignment and word justification.
Mixed Hebrew/Latin/numbers must form correctly ordered directed runs and choose
the fallback face. A combining grapheme must move to one face intact. Ligature
geometry distinguishes the authored one-third GDEF caret from approximate division.

Real automatic pagination and explicit page breaks are separate cases. Oversized
glyphs must terminate with diagnostics; missing coverage/bindings, rich table
layout, invalid selection and page input reject explicitly. Release-active checks
throw on failure. This does not qualify every script/font, incremental performance,
Word geometry or production editor input; see writer's basic profile contract.

Unsupported Unicode LS/PS-style break controls and discretionary soft hyphens reject
without rewriting the snapshot. Repeated full geometry and geometry after undo
are compared, not merely page counts.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Updated topology boundary

A basic 1x1 table now lays out successfully. The rejection scenario inserts a nested
table into its cell instead, confirming that unsupported nested flow still fails
explicitly. Existing body pagination/geometry assertions remain unchanged.

## Updated nested boundary

The former nested rejection now requires successful two-cell geometry. Rejection
is tested with an explicit page break inside the inner cell instead, maintaining
the unsupported-cell-break contract without treating supported nesting as an error.

## Outdent geometry (2026-12-08)

A two-line synthetic paragraph with left=-142, right=-284 and first=-72 must produce first origin 1226 and second origin 1298 twips in the default page frame. Hit-testing at the actual margin origin resolves byte zero and layout emits no issue. This establishes physical side coordinates, not full Word paragraph fidelity.


## Additional compatibility boundaries

The former blanket rejection of discretionary hyphens is replaced by positive geometry evidence: an interior soft hyphen has no advance/ink, a constrained break paints the actual hyphen glyph while preserving the original UTF-8 byte interval and text. Other unsupported break controls still reject without rewriting source.


## Actual Word-reference correction

The ordinary 80-twip after / 20-twip before boundary now requires an 80-twip gap. The former additive 100-twip assertion characterized an incorrect basic profile; the Word-reference correction uses maximum spacing without changing authored values.
