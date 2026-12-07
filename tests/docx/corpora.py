# SPDX-License-Identifier: LGPL-3.0-or-later
"""Admit pinned fixtures offline, then exercise actual C++ conversion and reports."""
import importlib.util
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zipfile
from packages import run, W


def qualify(executable, cache, output):
    source = Path(__file__).resolve().parents[1] / "corpora"
    spec = importlib.util.spec_from_file_location("fixture_qualification", source / "qualify.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    manifest = module.manifest(source / "manifest.json")
    module.checked_bytes(cache, manifest["notice"])
    output.mkdir(parents=True, exist_ok=True)
    for case in manifest["cases"]:
        module.qualify(module.checked_bytes(cache, case), case)
        original = cache / case["filename"]
        converted = output / case["filename"]
        required = {"table-floating": "floating-table", "table-cell-margin": "negative-table-indent"}.get(case["id"], "table-autofit")
        # Autofit alone is an information notice now, so that fixture imports strictly.
        strictly_supported = case["id"] == "tablePreferredWidth"
        if strictly_supported:
            run(executable, "inspect", original, expected=0, code="INFO table-autofit")
        else:
            run(executable, "inspect", original, expected=3, code=required)
        run(executable, "inspect", original, converted, "lossy", code=required)
        # A supported converted checkpoint must export and import without loss opt-in.
        run(executable, "inspect", converted, output / (case["id"] + "-second.docx"))
        with zipfile.ZipFile(converted) as archive:
            root = ET.fromstring(archive.read("word/document.xml"))
        tables = root.findall(f".//{{{W}}}tbl")
        expected_tables = {"table-cell-margin": 4, "tablePreferredWidth": 1, "table-floating": 2}[case["id"]]
        assert len(tables) == expected_tables
        if case["id"] == "tablePreferredWidth":
            width = tables[0].find(f"{{{W}}}tblPr/{{{W}}}tblW")
            assert width.get(f"{{{W}}}type") == "pct" and width.get(f"{{{W}}}w") == "3000"
        if case["id"] == "table-cell-margin":
            margins = [table.find(f"{{{W}}}tblPr/{{{W}}}tblCellMar/{{{W}}}left").get(f"{{{W}}}w") for table in tables]
            assert margins == ["142", "57", "0", "0"]
        print("PASS explicit limitation + converted-model roundtrip:", case["id"])
    print("No arbitrary-file or Word-render fidelity score is claimed.")


if __name__ == "__main__":
    qualify(Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]))
