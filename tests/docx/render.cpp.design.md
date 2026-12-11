# render.cpp: strict local DOCX/recovery/native-PDF probe

An explicit test tool links existing turjan::docx, renderer, host FontCatalog and
checkpoint codec. INPUT.docx and a fresh output directory are required. Strict
import is decoded/re-encoded through recovery, font resources are acquired, then
the canonical layout is rendered to native.pdf; saved.docx, checkpoint.bin and
summary.json are written alongside it. No Word, UI preferences, recovery database,
clipboard, service or network is accessed. Inputs remain read-only.

Exit 0 means no layout issues, 3 means unsupported import, 4 means reported layout
issues and 1 means an exception/invalid invocation. PDF page counts/visual fidelity
are independent evidence. Existing output directories reject rather than overwrite
previous captures. The private corpus harness supplies ASCII copied paths and
retains logs; source and installed host builds must use consistent SDK versions.

## Geometry qualification

geometry.csv records each page's retained line byte bounds, positions, advance,
height, baseline and quarter-turn reference at full double precision. It omits
allocated IDs because reopening may reallocate them. The harness requires exact
line-geometry equality after two exports, separately from semantic IO comparison.
Import-notice counts are informational and may fall after RGB normalization.
stdout structural diagnostics contain only sizes/identities, not document text.


## Header/image integration

Optional --edit applies one atomic body/header/note text-and-format edit plus inline-image width change to an isolated imported graph. Undo/Redo must preserve source ownership, then existing recovery/PDF/geometry/export outputs qualify the edited document. Input is always read-only and output requires a fresh directory.


## Memo integration qualification

--edit additionally exercises one table cell and every owned page-frame story. Image resizing shrinks width slightly so a full-width header logo remains feasible inside its fixed frame; pixels are retained. The source remains read-only. Stage diagnostics distinguish import from recovery failures.


## Book compatibility increment (Windows profile qualified)

Private read-only diagnostics include footer-story edits and layout-issue source IDs/cell geometry without printing source text. Original and edited routes still qualify recovery and actual standard saves into a fresh output directory.
