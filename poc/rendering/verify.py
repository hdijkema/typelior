# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independently inspect embedded fonts, text and rendered page geometry."""
import argparse
import json
import subprocess
from pathlib import Path

from PIL import Image, ImageChops, ImageStat
from pypdf import PdfReader


def verify(directory):
    """Cross-check the actual PDF with pypdf and Poppler, not its producer's API."""
    pdf = directory / "reference.pdf"
    reader = PdfReader(pdf)
    assert len(reader.pages) == 2, "Expected two explicit pages"
    fonts = {}
    for page in reader.pages:
        assert abs(float(page.mediabox.width) - 595.3) < .01
        assert abs(float(page.mediabox.height) - 841.9) < .01
        resources = page["/Resources"].get_object()
        for value in resources.get("/Font", {}).values():
            font = value.get_object()
            assert "/ToUnicode" in font, "Text mapping missing"
            face = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
            descriptor = face["/FontDescriptor"].get_object()
            assert any(key in descriptor for key in ("/FontFile", "/FontFile2", "/FontFile3")), "Font not embedded"
            fonts[str(font["/BaseFont"])] = str(font["/Subtype"])
    subprocess.run(["pdftotext", "-enc", "UTF-8", str(pdf), str(directory / "extracted.txt")], check=True)
    extracted = (directory / "extracted.txt").read_text(encoding="utf-8")
    assert "Cafe\u0301" in extracted, "Combining scalar sequence changed"
    assert "office" in extracted and "Page 1 of 2" in extracted and "Page 2 of 2" in extracted
    # Poppler may inject layout spaces and bidi formatting marks into RTL runs.
    # Check character preservation separately, and report that extraction limitation.
    compact = "".join(c for c in extracted if not c.isspace() and c not in "\u202a\u202b\u202c\u202d\u202e")
    assert "\u05e9\u05dc\u05d5\u05dd" in compact, "Hebrew characters/order lost"
    subprocess.run(["pdftoppm", "-r", "150", "-png", str(pdf), str(directory / "page")], check=True,
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    direct = Image.open(directory / "direct.ppm").convert("RGB")
    rendered = Image.open(directory / "page-1.png").convert("RGB")
    assert direct.size == rendered.size, "Physical page raster dimensions differ"
    direct.save(directory / "direct.png")
    for dx, dy, expected in ((10, 10, (255, 0, 0)), (30, 10, (0, 255, 0)),
                             (10, 30, (0, 0, 255)), (30, 30, (255, 255, 255))):
        point = (round((280 + dx) * 150 / 72), round((245 + dy) * 150 / 72))
        assert direct.getpixel(point) == expected and rendered.getpixel(point) == expected, "Image pixels changed"
    difference = ImageChops.difference(direct, rendered)
    means = ImageStat.Stat(difference).mean
    # Compare each line's ink envelope: whole-page white space cannot conceal
    # a displaced line. Antialiasing differences are allowed at the edges.
    boxes = []
    for top, bottom in [(90, 150), (180, 220), (240, 275), (310, 340), (350, 400), (440, 475), (1640, 1680)]:
        a = ImageChops.invert(direct.crop((80, top, 1150, bottom))).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
        b = ImageChops.invert(rendered.crop((80, top, 1150, bottom))).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
        assert a and b and max(abs(x - y) for x, y in zip(a, b)) <= 2, (top, a, b)
        boxes.append({"top_px": top, "direct": a, "pdf": b})
    report = {"pages": 2, "font_subsets": fonts, "unicode_combining_preserved": True,
              "rtl_characters_preserved_after_extractor_layout_filter": True,
              "pixel_size": direct.size, "mean_absolute_channel_difference": means,
              "line_ink_boxes": boxes,
              "limits": "Two explicit positioned pages only; no paginator, Word comparison, tagged PDF or full RTL copy/paste qualification."}
    (directory / "verification.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS independent font embedding/ToUnicode, text, A4 pages and line ink geometry")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    verify(parser.parse_args().directory)
