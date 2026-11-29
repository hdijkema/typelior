# Offline validation of reviewed Word observations

The script regenerates six synthetic DOCX inputs into an explicit build directory
and compares their exact hashes with the completed Word 16.0.20625 capture. It
requires full capture flags and checks scalar text (converting only paragraph and
soft-break controls), paragraph count, family request, size/bold, spacing, custom
tabs, compatibility mode 15, Dutch language, page dimensions/margins,
36-point default tabs, export profile and page counts. It never starts
Word; optional CTest integration needs standard-library Python only.

Hashes bind observations to source bytes, so changed fixtures require recapture and
review. Python 3.10/zlib byte reproducibility is the qualified environment. Original
PDF/DOCX outputs were independently reviewed by verify-capture.py; this offline
check validates their recorded observations, not absent binary artifacts or actual
writer layout/import. Assertion failures produce a nonzero result.
