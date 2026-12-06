# Independent span-flow output proof

Accepts an explicit artifact directory. pypdf checks each UTF-8 main/peer line,
per-row label and tail exactly once, with one outer header per page. Nested data
must also occur once. Poppler independently rasterizes page two; Pillow checks
both direct and PDF rasters leave the physical page margin clear. Requires explicit
Python dependencies Pillow/pypdf and pdftoppm on PATH. No authored graph is edited.
