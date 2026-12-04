# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF/raster proof: nested ink and borders stay inside exact rows."""
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader

directory = Path(sys.argv[1])
reader = PdfReader(directory / "row-heights.pdf")
assert len(reader.pages) == 1
assert "Minimum" in reader.pages[0].extract_text()
assert "AfterRows" in reader.pages[0].extract_text()
subprocess.run(["pdftoppm", "-r", "96", "-png", "-singlefile", str(directory / "row-heights.pdf"), str(directory / "row-heights")], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
left, bottom, width = json.loads((directory / "geometry.json").read_text())
scale = 96 / 1440
region = tuple(round(v * scale) for v in (left + 120, bottom + 120, left + width - 120, bottom + 1100))
for file in ("row-heights.ppm", "row-heights.png"):
    image = Image.open(directory / file).convert("RGB")
    assert image.crop(region).getextrema() == ((255, 255),) * 3, (file, region)
print("PASS independent PDF and direct raster: no nested text/border leak below exact row")
