# Design: verify-row-heights.py

## Row heights (2026-12-04)

pypdf independently checks exported text/page count; Poppler rasterizes PDF and Pillow compares a blank band below the exact row against direct RGB. Hidden nested ink/borders must not leak into that area. Explicit isolated artifact directory only.
