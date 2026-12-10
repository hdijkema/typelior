# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independently verify synthetic retained endnotes using Poppler and PDF fonts."""
import argparse
import json
import subprocess
from pathlib import Path

from PIL import Image, ImageChops, ImageFilter
from pypdf import PdfReader


def verify(folder, footnotes=False):
    """Check extracted numbers/body text, embedding and every page's ink geometry."""
    pdf = folder / ("footnotes.pdf" if footnotes else "endnotes.pdf")
    reader = PdfReader(pdf)
    assert len(reader.pages) >= 3
    for page in reader.pages:
        for entry in page["/Resources"]["/Font"].get_object().values():
            font = entry.get_object()
            assert "/ToUnicode" in font
            actual = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
            assert any(key in actual["/FontDescriptor"] for key in ("/FontFile", "/FontFile2", "/FontFile3"))
    extracted = subprocess.run(["pdftotext", "-enc", "UTF-8", str(pdf), "-"], check=True, capture_output=True).stdout.decode("utf-8")
    assert "\ufffc" not in extracted
    if footnotes:
        assert extracted.count("FOOT_ALPHA") == extracted.count("FOOT_BETA") == 1
        assert extracted.count("1") == extracted.count("2") == 2
        # Body text resumes above continued footers on later pages, so the PDF's
        # physical reading order can separate one repeated phrase across pages.
        tokens=extracted.split()
        assert all(tokens.count(word)==180 for word in ("retained","footnote","words"))
        assert extracted.index("BODY_START") < extracted.index("FOOT_ALPHA") < extracted.index("FOOT_BETA")
    else:
        assert extracted.count("NOTE_ALPHA") == extracted.count("NOTE_BETA") == 1
        assert extracted.count("XLIX") == 2
        assert " ".join(extracted.split()).count("retained endnote words") == 180
        assert extracted.index("Body begins.") < extracted.index("NOTE_ALPHA") < extracted.index("NOTE_BETA")
    reports = []
    for number in range(len(reader.pages)):
        prefix = folder / ("pdf-page-" + str(number))
        subprocess.run(["pdftoppm", "-f", str(number + 1), "-l", str(number + 1), "-singlefile", "-r", "96", "-png", str(pdf), str(prefix)], check=True, capture_output=True)
        rendered = Image.open(prefix.with_suffix(".png")).convert("RGB")
        retained = Image.open(folder / ("page-" + str(number) + ".ppm")).convert("RGB")
        assert rendered.size == retained.size
        def mask(image):
            return ImageChops.invert(image).convert("L").point(lambda value: 255 if value > 80 else 0)
        a, b = mask(retained), mask(rendered)
        assert a.getbbox() and b.getbbox()
        assert max(abs(x - y) for x, y in zip(a.getbbox(), b.getbbox())) <= 3
        def missing(first, second):
            count = first.histogram()[255]
            return ImageChops.subtract(first, second.filter(ImageFilter.MaxFilter(7))).histogram()[255] / max(1, count)
        error = max(missing(a, b), missing(b, a))
        assert error <= .03, (number, error)
        reports.append({"page": number + 1, "unmatched_ink": error})
    (folder / "verification.json").write_text(json.dumps({"pages": reports, "fonts_embedded": True, "note_kind": "footnote" if footnotes else "endnote", "limits": "Synthetic retained notes; no Word comparison or DOCX note admission."}, indent=2) + "\n", encoding="utf-8")
    print("PASS independent note PDF: text/number order, fonts and", len(reports), "page rasters")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--footnotes", action="store_true")
    args = parser.parse_args()
    verify(args.folder, args.footnotes)
