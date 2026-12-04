# SPDX-License-Identifier: LGPL-3.0-or-later
"""Observe actual Word split/join and compare bounded engine PDF content."""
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
    """Check real split separator/merged spans and exact label counts, not pixels."""
    here = Path(__file__).resolve().parent
    inputs = engine / "topology-reference-input"
    runpy.run_path(str(here / "generate-table-topology.py"))["generate"](inputs)
    source_hash = hashlib.sha256((inputs / "table-spans.docx").read_bytes()).hexdigest()
    baseline = here / "baselines/word-table-topology-16.0.20625.json"
    if word:
        manifest = json.loads((word / "manifest.json").read_text(encoding="utf-8"))
        assert manifest["complete"] and len(manifest["cases"]) == 2
        observations = []
        for observed in manifest["cases"]:
            stem = observed["id"]
            operation = observed["table_operation"]
            assert observed["input_sha256"] == source_hash
            expected_tables = 2 if operation["operation"] == "split" else 1
            assert operation["separator"] == "\r" and operation["split_tables"] == 2
            assert operation["result_tables"] == expected_tables
            with ZipFile(word / (stem + "-word.docx")) as package:
                root = ET.fromstring(package.read("word/document.xml"))
            tables = root.findall("w:body/w:tbl", W)
            assert len(tables) == expected_tables
            assert [len(t.findall("w:tr", W)) for t in tables] == ([2, 1] if expected_tables == 2 else [3])
            grids = [[int(n.get(A + "w")) for n in table.findall("w:tblGrid/w:gridCol", W)] for table in tables]
            # Word removes an unused internal boundary from the split upper
            # table. Compare actual cell widths, retaining that normalization.
            assert grids == ([[3000, 3000], [1000, 2000, 3000]] if expected_tables == 2 else [[1000, 2000, 3000]])
            assert sum(len(t.findall(".//w:tc", W)) for t in tables) == 7
            first_cell = tables[0].find("w:tr/w:tc", W)
            assert int(first_cell.find("w:tcPr/w:tcW", W).get(A + "w")) == 3000
            first_rows = [[int(c.find("w:tcPr/w:tcW", W).get(A + "w")) for c in table.findall("w:tr", W)[0].findall("w:tc", W)] for table in tables]
            text = "\n".join(p.extract_text() for p in PdfReader(word / (stem + ".pdf")).pages)
            labels = sorted(re.findall(r"Span[0-8]\b", text))
            assert labels == [f"Span{i}" for i in range(9)]
            observations.append({"operation": operation, "rows": [len(t.findall("w:tr", W)) for t in tables],
                                 "normalized_grids": grids, "first_row_widths": first_rows,
                                 "labels": labels, "pdf_sha256": observed["pdf_sha256"]})
        expected = {"complete": True, "word_build": manifest["word_build"], "input_sha256": source_hash,
                    "cases": observations, "grid_twips": [1000, 2000, 3000], "unique_owners": 7, "merged_width_twips": 3000,
                    "scope": "One synthetic horizontal-span table: actual Word Split, empty separator, separator-delete join, row counts, widths and retained content. No full DOCX/pixel/pagination parity."}
    else:
        expected = json.loads(baseline.read_text(encoding="utf-8"))
        assert expected["complete"] and expected["input_sha256"] == source_hash
    geometry = json.loads((engine / "topology.json").read_text(encoding="utf-8"))
    assert geometry["split_rows"] == [2, 1]
    for key in ("grid_twips", "unique_owners", "merged_width_twips"):
        assert geometry[key] == expected[key]
    assert geometry["split_first_row_widths"] == expected["cases"][0]["first_row_widths"]
    for name in ("split-table", "joined-table"):
        reader = PdfReader(engine / (name + ".pdf"))
        assert len(reader.pages) == 1
        labels = sorted(re.findall(r"Span[0-8]\b", reader.pages[0].extract_text()))
        assert labels == expected["cases"][0]["labels"]
    if record:
        assert word, "Recording needs an actual isolated Word capture"
        record.write_text(json.dumps(expected, indent=2) + "\n", encoding="utf-8")
    print("PASS table split/join against observed Word " + expected["word_build"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("engine", type=Path)
    parser.add_argument("--word", type=Path)
    parser.add_argument("--record", type=Path)
    args = parser.parse_args()
    verify(args.engine, args.word, args.record)
