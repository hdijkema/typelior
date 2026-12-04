# SPDX-License-Identifier: LGPL-3.0-or-later
"""Synthetic B.2 inputs for actual Word Split and separator-delete operations."""
import argparse
import hashlib
import json
from pathlib import Path
import runpy
import shutil
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def generate(destination):
    """Use horizontal spans; Word's COM Split rejects the vertical-span input."""
    runpy.run_path(str(Path(__file__).with_name("generate-table-spans.py")))["generate"](destination)
    source = destination / "table-spans.docx"
    ns = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}
    with ZipFile(source) as package:
        parts = {name: package.read(name) for name in package.namelist()}
    root = ET.fromstring(parts["word/document.xml"])
    cells = root.findall(".//w:tc", ns)
    top, second = cells[0], cells[2]
    for cell in (top, second):
        props = cell.find("w:tcPr", ns)
        props.remove(props.find("w:vMerge", ns))
    for paragraph in list(second.findall("w:p", ns)):
        second.remove(paragraph)
    for paragraph in list(top.findall("w:p", ns))[2:]:
        top.remove(paragraph)
        second.append(paragraph)
    assert [n.text for n in root.findall(".//w:t", ns) if n.text] == [f"Span{i}" for i in range(9)]
    assert not root.findall(".//w:vMerge", ns)
    parts["word/document.xml"] = ET.tostring(root, encoding="utf-8", xml_declaration=True)
    with ZipFile(source, "w", compression=ZIP_DEFLATED) as package:
        for name, data in parts.items():
            info = ZipInfo(name, date_time=(2000, 1, 1, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            package.writestr(info, data)
    cases = []
    for operation in ("split", "split-join"):
        stem = "table-topology-" + operation
        shutil.copyfile(source, destination / (stem + ".docx"))
        cases.append({"id": stem, "table_operation": operation})
    (destination / "cases.json").write_text(json.dumps(cases, indent=2) + "\n", encoding="utf-8")
    print("PASS horizontal split/join inputs", hashlib.sha256(source.read_bytes()).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("destination", type=Path)
    generate(parser.parse_args().destination)
