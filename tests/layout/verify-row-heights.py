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

subprocess.run(["pdftoppm", "-r", "96", "-png", "-singlefile", str(directory / "table-appearance.pdf"), str(directory / "table-appearance")], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
for file in ("table-appearance.ppm", "table-appearance.png"):
    image = Image.open(directory / file).convert("RGB")
    # Interior samples avoid glyphs/borders. Native style remains independent of UI theme.
    assert image.getpixel((300, 65)) == (217, 232, 251), (file, image.getpixel((300, 65)))
    assert image.getpixel((100, 170)) == (238, 245, 252), (file, image.getpixel((100, 170)))
    colors = image.crop((45, 45, 180, 110)).getcolors(20000)
    palette = {color for _, color in colors}
    assert (255, 238, 204) in palette and (51, 102, 153) in palette, file
print("PASS independent PDF/direct raster: preset fill, explicit fill and patterned foreground")
