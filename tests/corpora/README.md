# External DOCX fixture qualification

This first integration caches three pinned LibreOffice regression files: cell
margins, relative table width and floating tables. It checks bytes, bounded ZIP
packaging and selected OOXML properties. It does not import a document into the
engine, perform XSD validation, roundtrip DOCX or compare rendered output.

The manifest pins upstream revision, source URL, byte length, SHA256 and expected
XML feature values. The MPL notice is also fetched and hashed. Binary documents
remain in an ignored explicit cache and are not vendored or approved for public
redistribution by this manifest. Database/repository notices do not automatically
resolve every individual contributed document's rights.

## Explicit setup

From the Typelior root, using the existing Python 3.10+ test environment:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/corpora/fetch.py tests/corpora/manifest.json build/docx-corpus-cache
cmake -S tests/corpora -B build/corpora -DPython3_EXECUTABLE=C:/devel/dependencies/build-tools/Scripts/python.exe -DTYPELIOR_DOCX_CORPUS_DIR=C:/devel/zc5/FLTK/typelior/build/docx-corpus-cache
ctest --test-dir build/corpora -C Release --output-on-failure
```

The explicit fetch command alone accesses the network. Existing mismatching cache
files reject instead of being overwritten. Configuration and tests stay offline;
missing cache is an error, not a network request or an automatic passing skip.
The Visual Studio generator requires `-C Release` even for this script-only suite.

To include the four checks in a normal source/installed host suite, configure it
with `-DTYPELIOR_TEST_EXTERNAL_DOCX=ON`, the explicit corpus directory and Python
executable. The option defaults off; no application/runtime dependency is added.
Both maintained local source and installed host profiles have it enabled.

## Evidence boundaries

Three case tests verify the expected table count and margin/width/floating
attributes. A fourth test rejects same-size corrupted bytes, a deliberately wrong
semantic expectation and cache/manifest path escapes in private temporary state.
No Word process, external relationships, macros or user documents are executed.

The floating sample contains text-relative `w:tblpPr`, 142-twip distances to text
and `w:tblOverlap=never`. The percent-width sample uses OOXML pct value 3000:
that scale is 1/50 percent, different from the engine's hundredths-of-percent
model. These are future import/preservation requirements, not implemented mappings.

Keep package-fixture success separate from engine compatibility. The manifest
explicitly labels the engine DOCX I/O path not implemented. Future importer/
exporter/roundtrip/Word-rendering stages require their own assertions and status.
See ../../docs/DOCX-COMPATIBILITY-CORPORA.md and [floating-unit chapter](../../docs/ROADMAP.md#floating-floating-units-shared-foundation-and-delivery-plan).
