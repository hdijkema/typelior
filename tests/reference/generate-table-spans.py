# SPDX-License-Identifier: LGPL-3.0-or-later
"""Synthetic merged-grid DOCX oracle input; not an application file exporter."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"


def generate(destination):
    """Reuse the pinned paragraph/package generator and author explicit grid spans."""
    destination.mkdir(parents=True, exist_ok=True)
    case = {"id": "table-spans", "paragraphs": [{"text": ""}],
            "page": {"width": 7200, "height": 4800, "margin": 480}}
    cases = destination / "cases.json"
    cases.write_text(json.dumps([case], indent=2) + "\n", encoding="utf-8")
    base = runpy.run_path(str(Path(__file__).with_name("generate.py")))
    base["generate"](destination, cases)
    path = destination / "table-spans.docx"
    with ZipFile(path) as package:
        parts = {name: package.read(name) for name in package.namelist()}
    root = ET.fromstring(parts["word/document.xml"])
    body = root.find(f"{{{W}}}body")
    def element(parent, name, **attributes):
        return ET.SubElement(parent, f"{{{W}}}{name}", {f"{{{W}}}{k}": str(v) for k, v in attributes.items()})
    table = ET.Element(f"{{{W}}}tbl")
    props = element(table, "tblPr")
    element(props, "tblW", w=6000, type="dxa")
    element(props, "tblInd", w=0, type="dxa")
    element(props, "tblLayout", type="fixed")
    borders = element(props, "tblBorders")
    for side in ("top", "left", "bottom", "right", "insideH", "insideV"):
        element(borders, side, val="single", sz=4, color="000000")
    margins = element(props, "tblCellMar")
    for side in ("top", "left", "bottom", "right"):
        element(margins, side, w=108, type="dxa")
    grid = element(table, "tblGrid")
    for width in (1000, 2000, 3000):
        element(grid, "gridCol", w=width)
    for row in range(3):
        tr = element(table, "tr")
        columns = (0, 2) if row < 2 else (0, 1, 2)
        for column in columns:
            tc = element(tr, "tc")
            cp = element(tc, "tcPr")
            merged = row < 2 and column == 0
            width = 3000 if merged else (1000, 2000, 3000)[column]
            element(cp, "tcW", w=width, type="dxa")
            if merged:
                element(cp, "gridSpan", val=2)
                element(cp, "vMerge", val="restart" if row == 0 else "continue")
            labels = [0, 1, 3, 4] if merged and row == 0 else [] if merged else [row * 3 + column]
            for label in labels or [None]:
                document = ET.fromstring(base["document"]({"paragraphs": [{"text": "" if label is None else f"Span{label}"}]}))
                tc.append(copy.deepcopy(document.find(f"{{{W}}}body/{{{W}}}p")))
    body.insert(len(body) - 1, table)
    parts["word/document.xml"] = ET.tostring(root, encoding="utf-8", xml_declaration=True)
    with ZipFile(path, "w", compression=ZIP_DEFLATED) as package:
        for name, data in parts.items():
            info = ZipInfo(name, date_time=(2000, 1, 1, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            package.writestr(info, data)
    with ZipFile(path) as package:
        assert package.testzip() is None
        check = ET.fromstring(package.read("word/document.xml"))
        assert len(check.findall(f".//{{{W}}}gridSpan")) == 2
        assert len(check.findall(f".//{{{W}}}vMerge")) == 2
        assert [node.text for node in check.findall(f".//{{{W}}}t") if node.text] == [f"Span{i}" for i in (0, 1, 3, 4, 2, 5, 6, 7, 8)]
    print("PASS synthetic table oracle input", hashlib.sha256(path.read_bytes()).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("destination", type=Path)
    generate(parser.parse_args().destination)
