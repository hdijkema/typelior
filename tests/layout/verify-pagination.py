# SPDX-License-Identifier: LGPL-3.0-or-later
"""Check production PDF pagination and embedded Unicode fonts independently."""
import sys
from pathlib import Path
from pypdf import PdfReader


def verify(directory):
    for name, line_counts in (("widow", (5, 2)), ("chain", (5, 4))):
        reader = PdfReader(directory / (name + ".pdf"))
        assert len(reader.pages) == len(line_counts), name
        for page, count in zip(reader.pages, line_counts):
            text = page.extract_text()
            assert text.count("Line") == count, (name, count, text)
            assert abs(float(page.mediabox.width) - 450) < .01
            assert abs(float(page.mediabox.height) - 40) < .01
            for reference in page["/Resources"]["/Font"].get_object().values():
                font = reference.get_object()
                assert "/ToUnicode" in font
                face = font["/DescendantFonts"][0].get_object() if "/DescendantFonts" in font else font
                assert any(key in face["/FontDescriptor"] for key in ("/FontFile", "/FontFile2", "/FontFile3"))
    print("PASS PDF page/line counts, physical page sizes and embedded Unicode fonts")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve())
