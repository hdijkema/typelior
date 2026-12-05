# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF extraction/raster check for canonical quarter-turn cell text."""
from pathlib import Path
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader
root = Path(sys.argv[1])
reader = PdfReader(root / "cell-direction.pdf")
assert len(reader.pages) == 1
assert reader.pages[0].extract_text().count("RotatedText") == 3
subprocess.run(["pdftoppm", "-r", "96", "-png", "-singlefile", str(root / "cell-direction.pdf"), str(root / "cell-direction")], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
boxes = [list(map(float, line.split(","))) for line in (root / "geometry.csv").read_text().splitlines()]
assert len(boxes) == 3
for name in ("cell-direction.ppm", "cell-direction.png"):
    image = Image.open(root / name).convert("RGB")
    for index, (x, y, width, height) in enumerate(boxes):
        box = (int(x / 15) - 2, int(y / 15) - 2, int((x + width) / 15) + 3, int((y + height) / 15) + 3)
        crop = image.crop(box).convert("L")
        mask = crop.point(lambda value: 255 if value < 170 else 0)
        bounds = mask.getbbox()
        assert bounds is not None, (name, index)
        ink_width, ink_height = bounds[2] - bounds[0], bounds[3] - bounds[1]
        if index:
            assert ink_height > ink_width * 2, (name, index, bounds)
        else:
            assert ink_width > ink_height * 2, (name, index, bounds)
print("PASS independent PDF and direct raster: three searchable labels, horizontal/90/270 ink axes")
