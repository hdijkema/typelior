# Installed basic-layout qualification

The standalone project requests only the installed layout component, with normal
explicit dependency prefixes. A hash-pinned source font and generated Latin-only
font pair are required inputs. No implicit font/dependency download or Word launch
occurs. paragraphs.cpp tests the public layout/geometry API without any GUI.

An explicit TYPELIOR_FRIBIDI_SOURCE adds upstream BidiTest/BidiCharacterTest sources
and bundled Unicode 18 fixtures against the installed static SDK. Optional CAIRO_ROOT
adds the canonical image/PDF producer with FreeType and the previously qualified
static Cairo/pixman/zlib archives. Optional verifier Python adds independent output
inspection; CTest fixtures enforce producer-before-verifier and bounded timeouts.
Only that optional output proof uses drawing/PDF dependencies. Core/paragraph
consumers can configure without them. Current qualification is Windows/MSVC Release.

When CAIRO_ROOT is supplied, request the installed writer renderer component
rather than defining a local Cairo archive target. The producer links only that
public renderer API. This keeps static dependencies/export discovery under test
and removes a duplicate test-only backend while preserving independent PDF checks.

## Independent engine boundary

Headless types/operations now come directly from turjan-docengine through turjan
headers/namespace/targets. Native widgets remain in fltk_writer. There is one
canonical engine, with no duplicated model or payload schema. Rebuild consumers
after namespace extraction; persisted checkpoint fields/encoding are unchanged.

## Table geometry and independent output

When the renderer is enabled, typelior-table-layout produces a synthetic multi-page
table PDF, per-page direct RGB and geometry.json under build/layout/tables. A separate
typelior-table-pdf-independent CTest uses the explicit verifier Python, Pillow,
pypdf and Poppler. The table_pdf fixture orders production before verification.
The full layout suite now contains seven tests; no Word session is required.
