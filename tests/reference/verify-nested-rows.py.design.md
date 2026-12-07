# Offline nested-row reference gate

CTest reads the reviewed Word 16.0.20625 JSON baseline, regenerates deterministic
inputs in an automatically cleaned temporary folder and verifies source hashes.
It independently checks native PDF source lines once and all-level headers on
data pages. Word's retained innermost-header count is one overall: native keeps
its existing explicit all-level repeat policy. The success text reports this
difference rather than claiming exact Word behavior.

The only argument is the owned native PDF artifact folder. No Word process,
user document, database or OS clipboard is touched. Failures are nonzero. Font,
page packing, additional Word versions and production DOCX roundtrip remain open.
