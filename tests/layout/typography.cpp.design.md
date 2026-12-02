# Real font book typography geometry

This explicit-path executable consumes turjan::renderer and a pinned Liberation
Serif face, owning font bytes, synthetic documents and PageRenderer output. It
does not discover OS fonts or use user documents. Failure returns nonzero.

shape_run assertions measure actual HarfBuzz advances, glyph IDs, vertical metrics,
combining/optional-ligature and RTL cluster behavior, and explicit kerning off.
Layout fixtures check manual raise against surrounding baselines, clusters,
selection boxes, paint-run tracking continuity, nominal-size threshold equality,
scale-dependent wrapping and hit positions. Collapsed trailing whitespace can
share one visual caret; hit checks preserve that documented ambiguity.

An explicit folder receives the actual typography.pdf and typography.ppm. CTest's
typography_pdf fixture orders independent verification after production output.
This is an initial canonical geometry profile, not a Word/throughput benchmark.
