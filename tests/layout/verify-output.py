# SPDX-License-Identifier: LGPL-3.0-or-later
"""Inspect actual paginated PDF output independently of Cairo and the layout API."""
import argparse
import json
import subprocess
from pathlib import Path
from xml.etree import ElementTree as ET

from PIL import Image, ImageChops, ImageStat
from pypdf import PdfReader


def verify(directory):
    """Check font/text/page output plus per-line direct-vs-independent raster geometry."""
    geometry = json.loads((directory / "geometry.json").read_text(encoding="utf-8"))
    pdf = directory / "layout.pdf"
    reader = PdfReader(pdf)
    assert len(reader.pages) == geometry["pages"] == 4
    for page in reader.pages:
        assert abs(float(page.mediabox.width) - geometry["width_pt"]) < .01
        assert abs(float(page.mediabox.height) - geometry["height_pt"]) < .01
        fonts = page["/Resources"]["/Font"].get_object()
        for value in fonts.values():
            font = value.get_object()
            assert "/ToUnicode" in font
            actual = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
            assert any(key in actual["/FontDescriptor"] for key in ("/FontFile", "/FontFile2", "/FontFile3"))
    subprocess.run(["pdftotext", "-enc", "UTF-8", str(pdf), str(directory / "text.txt")], check=True)
    text = (directory / "text.txt").read_text(encoding="utf-8")
    assert "Typelior canonical layout" in text and "Second section" in text
    assert text.count("Alpha") == 80 and text.count("office") == 80 and text.count("Cafe\u0301") == 80
    subprocess.run(["pdftotext", "-bbox-layout", str(pdf), str(directory / "bbox.html")], check=True)
    bbox = ET.parse(directory / "bbox.html")
    page_lines = [len(page.findall(".//{*}line")) for page in bbox.findall(".//{*}page")]
    assert page_lines == [55, 55, 51, 1], page_lines
    subprocess.run(["pdftoppm", "-r", "150", "-png", str(pdf), str(directory / "page")], check=True,
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    direct = Image.open(directory / "direct.ppm").convert("RGB")
    rendered = Image.open(directory / "page-1.png").convert("RGB")
    assert direct.size == rendered.size
    direct.save(directory / "direct.png")
    checked = 0
    for top, height in geometry["first_page_lines"]:
        crop = (0, max(0, int(top * 150 / 72) - 2), direct.width, min(direct.height, int((top + height) * 150 / 72) + 3))
        a = ImageChops.invert(direct.crop(crop)).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
        b = ImageChops.invert(rendered.crop(crop)).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
        assert a and b and max(abs(x - y) for x, y in zip(a, b)) <= 2, (crop, a, b)
        checked += 1
    report = {"pages": len(reader.pages), "checked_first_page_lines": checked,
              "independently_extracted_page_line_counts": page_lines,
              "exact_combining_sequences": 80, "font_embedding_and_unicode": True,
              "mean_channel_difference": ImageStat.Stat(ImageChops.difference(direct, rendered)).mean,
              "limits": "Initial basic body profile; no Word layout-equivalence, rich objects, tagged PDF or performance claim."}
    (directory / "verification.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS independent canonical PDF: actual page flow, text/fonts and", checked, "line regions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    verify(parser.parse_args().directory)
