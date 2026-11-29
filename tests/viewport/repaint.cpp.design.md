# Retained page and incremental repaint regression

This Windows display-dependent installed-package test creates a synthetic
multi-page document and a real double-buffered FLTK window. DamageWindow records
the actual FLTK clip at window paint time. The canvas is deliberately offset from
the window origin to catch incorrect local/absolute damage coordinates.

ready polls the real background session without dispatching GUI timeouts. This
allows deterministic inspection between model mutation and widget publication,
even if the worker has already finished. A forced pending exposure must reproduce
the preceding page pixel for pixel, while public layout/hit APIs reject old geometry.

A short first-line insertion must retain some RGB tiles, evict affected tiles,
and paint less than a quarter of the canvas area. An offscreen edit and idle poll
must schedule no canvas/window paint. compare_full captures the partial screen,
forces a complete canvas repaint and compares the resulting RGB rows exactly.
Wrapping, large replacement while scrolled near the document end (scroll clamp), paragraph changes, history, large glyphs and page
dimensions exercise old/new ink removal and changed page counts. A focused timer
blink must damage less than a twentieth of the canvas; selection/collapse also
must match a full paint. Output records observed area/cache values, not a general
latency or long-document performance claim.

check_selection samples the interior of actual logical selection boxes and requires
both themed background pixels and contrasting glyph interiors. Blue light/dark
accents exercise white text, and a custom pale accent exercises dark text. Palette
changes must preserve canonical layout and remain within the shared 16 MiB cache.
Selection clearing is compared against a full paint to catch colored residue.

All fonts are explicit checked-in test inputs. No native clipboard, user recovery
store, patient document or Word process is accessed. The caller supplies an explicit
capture prefix; light/dark/pale PNGs are written under the test build directory.
Failures are exceptions reported to stderr/CTest; deadline overruns fail the test.
