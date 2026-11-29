# SPDX-License-Identifier: LGPL-3.0-or-later
"""Review actual Word DOCX/PDF outputs using independent XML/PDF/render tools."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from xml.etree import ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageDraw
from pypdf import PdfReader

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"


def paragraph_text(paragraph):
    text = ""
    for child in paragraph:
        if child.tag == f"{{{W}}}pPr":
            continue  # Formatting tab definitions are not authored tab characters.
        for node in child.iter():
            if node.tag == f"{{{W}}}t":
                text += node.text or ""
            elif node.tag == f"{{{W}}}tab":
                text += "\t"
            elif node.tag == f"{{{W}}}br":
                text += "\n"
    return text


def verify(directory):
    """Verify emitted files rather than treating a successful Word call as proof."""
    manifest = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    assert manifest["complete"] and len(manifest["cases"]) == 6
    cases = json.loads(Path(__file__).with_name("cases.json").read_text(encoding="utf-8"))
    tiles = []
    records = []
    for observed, case in zip(manifest["cases"], cases):
        stem = case["id"]
        assert observed["id"] == stem
        saved = directory / (stem + "-word.docx")
        pdf = directory / (stem + ".pdf")
        assert hashlib.sha256(saved.read_bytes()).hexdigest() == observed["resaved_sha256"]
        assert hashlib.sha256(pdf.read_bytes()).hexdigest() == observed["pdf_sha256"]
        with ZipFile(saved) as archive:
            assert archive.testzip() is None
            body = ET.fromstring(archive.read("word/document.xml")).find(f"{{{W}}}body")
            texts = [paragraph_text(p) for p in body.findall(f"{{{W}}}p")]
            assert texts == [p["text"] for p in case["paragraphs"]], (stem, texts)
        reader = PdfReader(pdf)
        assert len(reader.pages) == observed["pages"] == (2 if stem == "page-break" else 1)
        for page in reader.pages:
            assert abs(float(page.mediabox.width) - observed["width_pt"]) < .1
            assert abs(float(page.mediabox.height) - observed["height_pt"]) < .1
        fonts = subprocess.run(["pdffonts", str(pdf)], check=True, capture_output=True, text=True).stdout
        (directory / (stem + "-fonts.txt")).write_text(fonts, encoding="utf-8")
        subprocess.run(["pdftotext", "-bbox-layout", str(pdf), str(directory / (stem + "-bbox.html"))], check=True,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        subprocess.run(["pdftoppm", "-r", "96", "-png", str(pdf), str(directory / stem)], check=True,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        for number in range(1, len(reader.pages) + 1):
            image = Image.open(directory / f"{stem}-{number}.png").convert("RGB")
            tile = Image.new("RGB", (image.width, 330), "#eeeeee")
            ImageDraw.Draw(tile).text((10, 5), f"{stem} / page {number}", fill="black")
            tile.paste(image.crop((0, 0, image.width, 300)), (0, 30))
            tiles.append(tile)
        records.append({"id": stem, "pages": observed["pages"], "word_self_roundtrip_text_exact": True,
                        "pdf_dimensions_match": True, "font_report": fonts})
    sheet = Image.new("RGB", (tiles[0].width * 2, 330 * ((len(tiles) + 1) // 2)), "#dddddd")
    for i, tile in enumerate(tiles):
        sheet.paste(tile, ((i % 2) * tile.width, (i // 2) * 330))
    sheet.save(directory / "contact-sheet.png")
    report = {"word_version": manifest["word_version"], "word_build": manifest["word_build"],
              "cases": records,
              "limits": "Word self-roundtrip and reference output only; writer DOCX import/layout not implemented. PDF fallback fonts differ from the basic pinned-font engine fixture."}
    (directory / "verification.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS six Word DOCX self-roundtrips, seven rendered PDF pages and physical page dimensions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    verify(parser.parse_args().directory)
