# External DOCX fixtures and Word compatibility targets

The strict [OOXML import campaign](ooxmlimport/README.md) now registers all 164
DOCX inputs in LibreOffice's pinned `sw/qa/extras/ooxmlimport/data` directory.
Word is the behavior reference. An importer rejection remains a failing/open
compatibility target; LibreOffice behavior is not a functional ceiling. Inputs
not observed in Word remain unverified. Pipeline/model roundtrip and full Word
semantic/layout/editing fidelity are reported separately.

The original three pinned `ooxmlexport` files in `manifest.json` remain narrow
byte/ZIP/XML feature guards. `tests/docx/corpora.py` additionally checks their
current diagnostic contracts and explicitly lossy converted-model roundtrips.
That test is named `typelior-docx-corpus-diagnostics` and labelled **not-word-parity**:
its expected rejection is not a compatibility pass for those originals.

Only explicit `fetch.py MANIFEST CACHE` accesses the network. All configurations
and tests operate offline against size/SHA256-checked inputs. Cache binaries and
the MPL notice remain ignored, without a public redistribution approval. Paths,
source pins and test-source provenance are documented per manifest.

The original fixture suite can still be set up from this repository:

```powershell
python tests/corpora/fetch.py tests/corpora/manifest.json tests/libreoffice-tests/documents
cmake -S tests/corpora -B build/corpora -DPython3_EXECUTABLE=C:/devel/dependencies/build-tools/Scripts/python.exe -DTYPELIOR_DOCX_CORPUS_DIR=C:/devel/zc5/FLTK/typelior/tests/libreoffice-tests/documents
ctest --test-dir build/corpora -C Release --output-on-failure
```

Missing/changed cache fails instead of downloading or passing a skip. The normal
host may enable these four package guards with TYPELIOR_TEST_EXTERNAL_DOCX; the
larger strict campaign is a separate CMake suite with real currently failing
targets. No runtime application dependency is introduced. See the single
[roadmap](../../docs/ROADMAP.md), [evidence](../../docs/QUALITY.md) and
[research inventory](../../docs/DOCX-COMPATIBILITY-CORPORA.md).
