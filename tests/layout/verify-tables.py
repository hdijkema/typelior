# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independently render/check canonical table PDF against direct cell rasters."""
import argparse
import json
import math
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageChops
from pypdf import PdfReader


def verify(directory):
    """Check embedded text/fonts and table/cell ink using Poppler, not engine helpers."""
    geometry = json.loads((directory / "geometry.json").read_text(encoding="utf-8"))
    pdf = directory / "tables.pdf"
    reader = PdfReader(pdf)
    assert len(reader.pages) == geometry["pages"] >= 2
    assert len(geometry["cells"]) == 24
    text = "\n".join(page.extract_text() for page in reader.pages)
    assert "Table before" in text and "Table after" in text and "café" in text
    for row in range(12):
        for column in ("left", "right"):
            assert re.search(rf"R{row}\s+{column}\b", text), (row, column, text)
    for page in reader.pages:
        assert abs(float(page.mediabox.width) - geometry["width_pt"]) < .01
        assert abs(float(page.mediabox.height) - geometry["height_pt"]) < .01
        for reference in page["/Resources"]["/Font"].get_object().values():
            font = reference.get_object()
            assert "/ToUnicode" in font
            face = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
            assert any(key in face["/FontDescriptor"] for key in ("/FontFile", "/FontFile2", "/FontFile3"))
    subprocess.run(["pdftoppm", "-r", "96", "-png", str(pdf), str(directory / "page")],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    paths = sorted(directory.glob("page-*.png"), key=lambda path: int(path.stem.rsplit("-", 1)[1]))
    assert len(paths) == len(reader.pages)
    direct = [Image.open(directory / f"direct-{i + 1}.ppm").convert("RGB") for i in range(len(paths))]
    rendered = [Image.open(path).convert("RGB") for path in paths]
    for a, b in zip(direct, rendered):
        assert a.size == b.size == (480, 320)
    for page, x, y, width, height in geometry["cells"]:
        # Exclude borders from text-envelope comparison, then separately require
        # visible grid strokes at the top/left physical cell boundaries.
        crop = (math.floor((x + 2) * 96 / 72), math.floor((y + 2) * 96 / 72),
                math.ceil((x + width - 2) * 96 / 72), math.ceil((y + height - 2) * 96 / 72))
        a, b = [ImageChops.invert(image.crop(crop)).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
                for image in (direct[page], rendered[page])]
        assert a and b and max(abs(i - j) for i, j in zip(a, b)) <= 2, (page, crop, a, b)
        for image in (direct[page], rendered[page]):
            for px, py in ((x, y + height / 2), (x + width / 2, y)):
                cx, cy = round(px * 96 / 72), round(py * 96 / 72)
                # A 0.5 pt stroke at 96 dpi can straddle two partially covered
                # pixels in Cairo; require visible ink, not a fully black pixel.
                assert image.convert("L").crop((cx - 2, cy - 2, cx + 3, cy + 3)).getextrema()[0] < 200
    nested = PdfReader(directory / "nested.pdf")
    assert len(nested.pages) == 1
    nested_text = nested.pages[0].extract_text()
    for reference in nested.pages[0]["/Resources"]["/Font"].get_object().values():
        font = reference.get_object()
        assert "/ToUnicode" in font
        face = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
        assert any(key in face["/FontDescriptor"] for key in ("/FontFile", "/FontFile2", "/FontFile3"))
    for label in ("Nested table", "Outer before", "Outer after", "Outer right", "Inside left", "Inside right"):
        assert label in nested_text, (label, nested_text)
    subprocess.run(["pdftoppm", "-r", "96", "-png", str(directory / "nested.pdf"), str(directory / "nested")],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    nested_direct = Image.open(directory / "nested-direct.ppm").convert("RGB")
    nested_pdf = Image.open(directory / "nested-1.png").convert("RGB")
    assert nested_direct.size == nested_pdf.size == (480, 320)
    nested_cells = json.loads((directory / "nested.json").read_text(encoding="utf-8"))["cells"]
    assert len(nested_cells) == 4
    for x, y, width, height in nested_cells:
        crop = (math.floor((x + 2) * 96 / 72), math.floor((y + 2) * 96 / 72),
                math.ceil((x + width - 2) * 96 / 72), math.ceil((y + height - 2) * 96 / 72))
        a, b = [ImageChops.invert(image.crop(crop)).convert("L").point(lambda p: 255 if p > 64 else 0).getbbox()
                for image in (nested_direct, nested_pdf)]
        assert a and b and max(abs(i - j) for i, j in zip(a, b)) <= 2, ("nested", crop, a, b)
        for image in (nested_direct, nested_pdf):
            for px, py in ((x, y + height / 2), (x + width / 2, y)):
                cx, cy = round(px * 96 / 72), round(py * 96 / 72)
                assert image.convert("L").crop((cx - 2, cy - 2, cx + 3, cy + 3)).getextrema()[0] < 200
    widths = PdfReader(directory / "widths.pdf")
    assert len(widths.pages) == 1 and "Narrow" in widths.pages[0].extract_text()
    subprocess.run(["pdftoppm", "-r", "96", "-png", "-singlefile", str(directory / "widths.pdf"), str(directory / "widths")],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    cells = json.loads((directory / "widths-geometry.json").read_text(encoding="utf-8"))
    assert len(cells) == 6 and abs(cells[0][2] - 78) < .001
    for path in (directory / "widths-direct.ppm", directory / "widths.png"):
        image = Image.open(path).convert("L")
        for x, y, width, height in cells:
            for px, py in ((x, y + height / 2), (x + width / 2, y)):
                cx, cy = round(px * 96 / 72), round(py * 96 / 72)
                assert image.crop((cx - 2, cy - 2, cx + 3, cy + 3)).getextrema()[0] < 200

    spans = PdfReader(directory / "spans.pdf")
    assert len(spans.pages) == 1
    span_text = spans.pages[0].extract_text()
    for index in range(9):
        assert len(re.findall(rf"Span{index}\b", span_text)) == 1, (index, span_text)
    subprocess.run(["pdftoppm", "-r", "96", "-png", "-singlefile", str(directory / "spans.pdf"), str(directory / "spans")],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    span_cells = json.loads((directory / "spans.json").read_text(encoding="utf-8"))
    assert len(span_cells) == 6 and abs(span_cells[0][2] - 150) < .001
    for path in (directory / "spans-direct.ppm", directory / "spans.png"):
        image = Image.open(path).convert("L")
        for x, y, width, height in span_cells:
            for px, py in ((x, y + height / 2), (x + width / 2, y)):
                cx, cy = round(px * 96 / 72), round(py * 96 / 72)
                assert image.crop((cx - 2, cy - 2, cx + 3, cy + 3)).getextrema()[0] < 200
        x, y, width, height = span_cells[0]
        # Imaginary internal column/row edges must remain paper, not hidden grid ink.
        for px, py in ((x + 50, y + height - 5), (x + width - 5, y + height / 2)):
            cx, cy = round(px * 96 / 72), round(py * 96 / 72)
            assert image.crop((cx - 1, cy - 1, cx + 2, cy + 2)).getextrema()[0] > 240

    # Independent text extraction must see each moved paragraph exactly once.
    for name in ("split-table", "joined-table"):
        topology_pdf = PdfReader(directory / (name + ".pdf"))
        assert len(topology_pdf.pages) == 1
        topology_text = topology_pdf.pages[0].extract_text()
        for index in range(9):
            assert len(re.findall(rf"Span{index}\b", topology_text)) == 1, (name, index)

    aligned_pdf = PdfReader(directory / "cell-alignment.pdf")
    aligned_text = aligned_pdf.pages[0].extract_text()
    for label in ("AlignTop", "AlignMiddle", "AlignBottom", "Tall0", "Tall1", "Tall2", "Tall3"):
        assert aligned_text.count(label) == 1, (label, aligned_text)
    y = json.loads((directory / "cell-alignment.json").read_text())
    assert y[0] < y[1] < y[2] and abs(2*y[1]-y[0]-y[2]) < .02
    extracted = {}
    def aligned_fragment(text, cm, tm, font, size):
        for label in ("AlignTop", "AlignMiddle", "AlignBottom"):
            if label in text:
                extracted[label] = tm[4]*cm[1]+tm[5]*cm[3]+cm[5]
    aligned_pdf.pages[0].extract_text(visitor_text=aligned_fragment)
    values = [extracted[label] for label in ("AlignTop", "AlignMiddle", "AlignBottom")]
    assert values[0] > values[1] > values[2] and abs(values[0]+values[2]-2*values[1]) < .1, values

    report = {"pages": len(reader.pages), "cells_checked": 24, "nested_cells_checked": 4,
              "preferred_width_cells_checked": 6, "spanning_cells_checked": 6, "text_and_fonts": True,
              "split_join_content_once": True,
              "independent_cell_text_envelopes_and_borders": True, "tolerance_device_pixels": 2,
              "limits": "Automatic/preferred columns, unsplit rows, synthetic Latin fixture; no Word parity or tagged table PDF claim."}
    (directory / "verification.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS independent table PDF: text/fonts, 24 outer, 4 nested and 6 preferred-width cell borders")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    verify(parser.parse_args().directory)
