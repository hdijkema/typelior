# SPDX-License-Identifier: LGPL-3.0-or-later
"""Compare an actual FLTK page capture against an independent PDF rasterizer."""
import argparse
import json
import math
import subprocess
from pathlib import Path

from PIL import Image, ImageChops
from pypdf import PdfReader


def verify(directory):
    """Use exported physical geometry and independently rendered page ink bounds."""
    metadata = json.loads((directory / "geometry.json").read_text(encoding="utf-8"))
    pdf = directory / "viewport.pdf"
    reader = PdfReader(pdf)
    assert len(reader.pages) == metadata["pages"] >= 3
    for page in reader.pages:
        for value in page["/Resources"]["/Font"].get_object().values():
            font = value.get_object()
            assert "/ToUnicode" in font
            actual = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
            assert any(name in actual["/FontDescriptor"] for name in ("/FontFile", "/FontFile2", "/FontFile3"))
    subprocess.run(["pdftotext", "-enc", "UTF-8", str(pdf), str(directory / "text.txt")], check=True)
    text = (directory / "text.txt").read_text(encoding="utf-8")
    assert "Typelior native page viewport" in text and text.count("Cafe\u0301") == 80
    screen = Image.open(directory / "viewport.png").convert("RGB")
    device = screen.width / metadata["window"][0]
    assert abs(screen.height / metadata["window"][1] - device) < .01
    dpi = metadata["dpi"] * device
    subprocess.run(["pdftoppm", "-f", "1", "-singlefile", "-r", str(dpi), "-png", str(pdf),
                    str(directory / "pdf-page")], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    reference = Image.open(directory / "pdf-page.png").convert("RGB")
    x, y, width, height = metadata["page"]
    # FLTK snaps the tile/page origin to logical pixels before device sampling.
    left, top = round(x) * device, round(y) * device
    paper = screen.crop((round(left), round(top), round(left) + reference.width, round(top) + reference.height))
    paper.save(directory / "screen-page.png")
    checked = 0
    for line_top, line_height in metadata["first_page_lines"]:
        # At preview zoom, neighbouring baselines are only ten pixels apart.
        # Compare non-overlapping line boxes so adjacent text cannot enter a bbox.
        region = (4, max(0, math.ceil(line_top * dpi / 72)), reference.width - 4,
                  min(reference.height - 4, math.ceil((line_top + line_height) * dpi / 72)))
        def ink(image):
            return ImageChops.invert(image.crop(region)).convert("L").point(lambda value: 255 if value > 80 else 0).getbbox()
        a, b = ink(paper), ink(reference)
        assert a and b and max(abs(first - second) for first, second in zip(a, b)) <= 3, (checked, a, b)
        checked += 1
    assert checked == metadata["lines"]
    report = {"pages": len(reader.pages), "screen_device_scale": device, "checked_first_page_lines": checked,
              "ink_tolerance_device_pixels": 3, "fonts_embedded": True, "exact_combining_sequences": 80,
              "limits": "Windows/native display fixture, initial body profile; no Word parity or performance claim."}
    (directory / "verification.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS actual FLTK screen/PDF geometry:", checked, "line regions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    verify(parser.parse_args().directory)
