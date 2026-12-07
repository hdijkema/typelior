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
