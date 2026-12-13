# private_corpus.py: explicit local DOCX/PDF preservation campaign

The caller supplies an input folder, fresh output directory and built IO/render
executables. Each DOCX and adjacent PDF is captured with a SHA-256 into a numbered
case directory; source size/time stability and final DOCX hash guard read-only
inputs. Local reports retain filenames/hashes; these supplied documents and their
reports are never public fixtures or release content.

Strict import/export, two semantic comparisons/reopen cycles, checkpoint roundtrip
and independent native rendering use existing test binaries. Unsupported inputs
are classified separately from errors/preserved cases. Page counts against the
supplied Word PDF are reported separately and require visual review; equal counts
are not visual equivalence. Dependencies are Python 3.10+ and test-only pypdf.
Commands have a bounded timeout. No Word automation or normal recovery is used.

Run from the host checkout with --inputs tests/testdocs --output build/<fresh-run>
--io <typelior-docx-io.exe> --renderer <typelior-docx-render.exe>. No inputs are
registered as mandatory CI fixtures. Consult DOCX-COMPATIBILITY-CORPORA.md for
public pinned corpora and the single ROADMAP.md for remaining profile work.

## Adjacent PDF targets and native editing

`--paired-only` filters the explicit input directory to same-basename DOCX/PDF
pairs. Captured bytes, not a document-name exception, drive every stage. A strict
unsupported import becomes an import-gap and contributes to the nonzero exit;
parser/render/model failures remain failed cases. The report explicitly keeps
full Word fidelity unqualified even when native preservation succeeds.

Paired targets additionally run renderer --edit, edited save/reopen and semantic
comparison. Optional --native supplies the existing explicit-path two-view native
probe, run sequentially after headless work for each admitted file. It uses no OS
input, Word or user recovery/preferences. Native executable ownership is separate
from the local native-summary dictionary. Original PDFs now receive the same final
SHA256 immutability check as DOCX inputs. Default unpaired mode remains a local
diagnostic/preservation campaign; its unsupported category is not a Word score.

The twelve local LibreOffice pairs qualify both success and failure branches; an
isolated one-paragraph/no-PDF control checks the old default path. PDF font/raster
observations and manual page review remain separate from this native gate.
