# Synthetic DOCX reference input generator

`generate(destination)` reads adjacent cases.json and emits six small packages
outside the source tree. Python standard-library XML/ZIP facilities are reused;
there is no production DOCX reader/writer here and no network/Word dependency.
`document` maps explicit authored fields to minimal WordprocessingML nodes. Font
requests are Liberation Serif; font files are not bundled or verified by this tool.

Stable ZIP timestamps and element order permit byte comparison on the same Python
environment. Each output is reopened and checked for ZIP CRC and XML well-formedness.
This does not prove OOXML schema compliance, successful opening in Word or layout.
Malformed case inputs raise ordinary Python exceptions; output is test data only.
Run with `py -3.10 tests/reference/generate.py build/reference-inputs`.

The completed capture and its precise validation scope are in README.md. No user documents or
patient data are read. Existing same-named files in the chosen output directory
are overwritten deliberately; reference captures belong in a separate directory.

Explicit settings.xml and its relationship/content type select compatibility mode
15 and a 720-twip default tab; runs declare Dutch language. These remove captured
host defaults (old compatibility mode 12 and 35.4-point tabs) from the reference
profile. Custom tab definitions remain authored paragraph formatting. The updated
inputs were opened, resaved and PDF-exported in Word 16.0.20625.

## Paragraph Word references (2026-12-03)

generate(destination, case_file=None) supports an optional synthetic case list while retaining exact default fixture bytes. New optional flags map to keepNext/keepLines/widowControl, exact line spacing and custom physical page dimensions. Case IDs are restricted before writing files. Default cases still use the original XML/ZIP order and metadata, proven by the existing offline baseline.
