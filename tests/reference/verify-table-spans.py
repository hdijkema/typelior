# SPDX-License-Identifier: LGPL-3.0-or-later
"""Compare a bounded merged-grid case to an observed Word reference or baseline."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile
from pypdf import PdfReader

W = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}
A = "{" + W["w"] + "}"


def verify(engine, word=None, record=None):
    """Qualify topology/content/physical width; do not imply full pixel/row-height parity."""
    here = Path(__file__).resolve().parent
    baseline = here / "baselines/word-table-spans-16.0.20625.json"
    inputs = engine / "reference-input"
    runpy.run_path(str(here / "generate-table-spans.py"))["generate"](inputs)
    source_hash = hashlib.sha256((inputs / "table-spans.docx").read_bytes()).hexdigest()
    if word:
        manifest = json.loads((word / "manifest.json").read_text(encoding="utf-8"))
        assert manifest["complete"] and len(manifest["cases"]) == 1
        observed = manifest["cases"][0]
        assert observed["input_sha256"] == source_hash and observed["pages"] == 1
        saved = word / "table-spans-word.docx"
        with ZipFile(saved) as package:
            root = ET.fromstring(package.read("word/document.xml"))
        grid = [int(n.get(A + "w")) for n in root.findall(".//w:tblGrid/w:gridCol", W)]
        cells = root.findall(".//w:tc", W)
        continuing = [c for c in cells if c.find("w:tcPr/w:vMerge", W) is not None and c.find("w:tcPr/w:vMerge", W).get(A + "val", "continue") == "continue"]
        assert grid == [1000, 2000, 3000] and len(cells) == 7 and len(continuing) == 1
        merged = cells[0]
        assert merged.find("w:tcPr/w:gridSpan", W).get(A + "val") == "2"
        assert merged.find("w:tcPr/w:vMerge", W).get(A + "val") == "restart"
        assert [n.text for n in merged.findall(".//w:t", W)] == ["Span0", "Span1", "Span3", "Span4"]
        word_labels = re.findall(r"Span[0-8]\b", "\n".join(p.extract_text() for p in PdfReader(word / "table-spans.pdf").pages))
        assert sorted(word_labels) == [f"Span{i}" for i in range(9)]
        expected = {"complete": True, "word_version": manifest["word_version"], "word_build": manifest["word_build"],
                    "input_sha256": source_hash, "word_pdf_sha256": observed["pdf_sha256"],
                    "unique_owners": 6, "grid_twips": grid, "merged_width_twips": 3000,
                    "merged_paragraphs": ["Span0", "Span1", "Span3", "Span4"], "labels": sorted(word_labels),
                    "scope": "One synthetic 2x2 merged area: ownership, content and physical width; no full Word pixel/pagination/DOCX roundtrip parity."}
    else:
        expected = json.loads(baseline.read_text(encoding="utf-8"))
        assert expected["complete"] and expected["input_sha256"] == source_hash
    pdf = PdfReader(engine / "spans.pdf")
    assert len(pdf.pages) == 1
    labels = re.findall(r"Span[0-8]\b", pdf.pages[0].extract_text())
    assert sorted(labels) == expected["labels"]
    cells = json.loads((engine / "spans.json").read_text(encoding="utf-8"))
    assert len(cells) == expected["unique_owners"] and abs(cells[0][2] * 20 - expected["merged_width_twips"]) < .001
    if record:
        assert word, "Recording requires a real Word capture"
        record.write_text(json.dumps(expected, indent=2) + "\n", encoding="utf-8")
    print("PASS merged-table ownership/content/width against Word " + expected["word_build"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("engine", type=Path)
    parser.add_argument("--word", type=Path)
    parser.add_argument("--record", type=Path)
    args = parser.parse_args()
    verify(args.engine, args.word, args.record)
