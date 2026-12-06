# Independent alignment output and Word-observation proof

pypdf checks native marker occurrences/pages and exact canonical long/nested data
counts. Poppler independently renders marker-only interior regions; Pillow compares
their vertical ink envelopes with direct Cairo rasters and expected alignment zones.
The reviewed four-case Word baseline is independent evidence for fragment alignment
and source occurrence. Regenerated synthetic DOCX hashes must match that capture;
the test never launches Word. It does not assert matching full page geometry/fonts
or automatic row-height interpretation. Requires Pillow/pypdf/Poppler explicitly.
