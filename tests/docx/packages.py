# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent Python ZIP/XML inputs and checks around the installed C++ API."""
import io
from pathlib import Path
import subprocess
import sys
import zipfile
import xml.etree.ElementTree as ET

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
R = "http://schemas.openxmlformats.org/package/2006/relationships"
T = "http://schemas.openxmlformats.org/package/2006/content-types"


def package(body, prefix="x", extra=(), main_prefix=""):
    """Use unrelated part names and prefixes to catch filename/prefix assumptions."""
    document = f'<{prefix}:document xmlns:{prefix}="{W}"><{prefix}:body>{body}</{prefix}:body></{prefix}:document>'
    relationships = f'<Relationships xmlns="{R}"><Relationship Id="main" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="content/main.xml"/></Relationships>'
    types = f'<Types xmlns="{T}"><Override PartName="/content/main.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>'
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, value in [("_rels/.rels", relationships), ("[Content_Types].xml", types), ("content/main.xml", main_prefix + document), *extra]:
            archive.writestr(name, value)
    return output.getvalue()


def run(executable, *args, expected=0, code=None):
    result = subprocess.run([str(executable), *map(str, args)], capture_output=True, encoding="utf-8", errors="replace", timeout=20)
    if result.returncode != expected or (code and code not in result.stdout):
        raise AssertionError(f"{args}: exit {result.returncode}\n{result.stdout}\n{result.stderr}")
    return result.stdout


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    run(executable, folder / "native")
    # Verify C++ output through a different ZIP and XML implementation.
    with zipfile.ZipFile(folder / "native/docx-tables.docx") as archive:
        assert archive.testzip() is None
        root = ET.fromstring(archive.read("word/document.xml"))
        assert len(root.findall(f".//{{{W}}}tbl")) == 2
        assert root.find(f".//{{{W}}}gridSpan") is not None
        assert root.find(f".//{{{W}}}vMerge") is not None
        assert root.find(f".//{{{W}}}tblHeader") is not None
        assert root.find(f".//{{{W}}}bookmarkStart").get(f"{{{W}}}name") == "SyntheticBookmark"
        assert "Nested text" in "".join(root.itertext())
    text = "Café &amp; 世界"
    good = package(f'<x:p><x:r><x:t>{text}</x:t><x:tab/><x:t>tab</x:t><x:br/><x:t>line</x:t></x:r></x:p>')
    input_path, output_path = folder / "alternate-part.docx", folder / "converted.docx"
    input_path.write_bytes(good)
    run(executable, "inspect", input_path, output_path)
    with zipfile.ZipFile(output_path) as archive:
        root = ET.fromstring(archive.read("word/document.xml"))
        assert "Café & 世界tabline" == "".join(root.itertext())
        assert root.find(f".//{{{W}}}tab") is not None and root.find(f".//{{{W}}}br") is not None
    cases = {
        "not-zip": (b"Not a ZIP", 1, None),
        "traversal": (package('<x:p/>', extra=[("../outside", "bad")]), 1, None),
        "duplicate-case": (package('<x:p/>', extra=[("CONTENT/MAIN.XML", "bad")]), 1, None),
        "macro": (package('<x:p/>', extra=[("word/vbaProject.bin", "bad")]), 1, None),
        "doctype": (package('<x:p/>', main_prefix='<!DOCTYPE x:document [<!ENTITY x "bad">]>'), 1, None),
        "numbering": (package('<x:p><x:pPr><x:numPr/></x:pPr></x:p>'), 3, "unsupported-property"),
        "image": (package('<x:p><x:r><x:drawing/></x:r></x:p>'), 3, "inline-feature"),
        "floating": (package('<x:tbl><x:tblPr><x:tblpPr/></x:tblPr><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid><x:tr><x:tc><x:p/></x:tc></x:tr></x:tbl>'), 3, "floating-table"),
    }
    for name, (data, expected, code) in cases.items():
        path = folder / (name + ".docx")
        path.write_bytes(data)
        run(executable, "inspect", path, expected=expected, code=code)
    # Explicit opt-in still reports omissions; strict remains the default.
    run(executable, "inspect", folder / "numbering.docx", folder / "lossy.docx", "lossy", code="unsupported-property")
    print("PASS independent ZIP/XML, alternate OPC/prefix, hostile inputs and explicit omission contracts")


if __name__ == "__main__":
    qualify(Path(sys.argv[1]), Path(sys.argv[2]))
