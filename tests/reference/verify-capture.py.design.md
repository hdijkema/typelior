# Independent verification of Word reference artifacts

verify checks completed capture hashes, reads the actual saved DOCX with stdlib
ZIP/XML facilities, and compares every known fixture paragraph's exact Unicode/
tabs/soft breaks. Formatting property nodes are excluded from text extraction;
custom tab definitions are not authored tab characters. This narrow fixture reader
is not a production DOCX importer or a promise about arbitrary OOXML packages.

pypdf checks physical PDF page count/dimensions against observed settings within
0.1 point. Poppler independently lists font subsets, emits word bounding boxes and
renders all seven pages at 96 dpi. A contact sheet shows the relevant top content
of every small fixture; the rendered full pages remain available for inspection.
Both semantic checks and visual review are required before recording acceptance.

The verified result is Word's own import/resave plus reference output, not writer's
DOCX roundtrip or layout equivalence. Unicode reference PDF uses actual Office/
system fallback faces (MS Mincho, Segoe UI Emoji and Aptos in addition to Liberation
Serif); these fonts are not bundled or required by the open-source application.
Word renders the regional indicators as NL in this profile; a better emoji result
must not be rejected merely for differing from that reference behavior.

All inputs are synthetic, paths explicit, subprocess arguments structured. The
optional tools require Pillow/pypdf/Poppler, with no active Word instance or network.
verification.json and font/bbox/image artifacts stay under the chosen build folder.
