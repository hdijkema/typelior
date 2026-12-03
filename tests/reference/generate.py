# SPDX-License-Identifier: LGPL-3.0-or-later
"""Generate synthetic DOCX reference inputs using only Python's standard library."""
import argparse
import json
import re
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
ET.register_namespace("w", W)


def element(parent, name, value=None):
    """Add a WordprocessingML node; values are explicit authored settings."""
    attributes = {} if value is None else {f"{{{W}}}val": str(value)}
    return ET.SubElement(parent, f"{{{W}}}{name}", attributes)


def document(case):
    """Keep breaks/tabs structural in DOCX and pin physical page/style inputs."""
    root = ET.Element(f"{{{W}}}document")
    body = element(root, "body")
    for paragraph in case["paragraphs"]:
        p = element(body, "p")
        props = element(p, "pPr")
        if paragraph.get("page_break_before"):
            element(props, "pageBreakBefore")
        for key, tag in (("keep_with_next", "keepNext"), ("keep_lines", "keepLines"), ("widow_control", "widowControl")):
            if key in paragraph:
                element(props, tag, int(paragraph[key]))
        spacing = element(props, "spacing")
        spacing.set(f"{{{W}}}before", str(paragraph.get("before", 0)))
        spacing.set(f"{{{W}}}after", str(paragraph.get("after", 0)))
        if "line_spacing" in paragraph:
            spacing.set(f"{{{W}}}line", str(paragraph["line_spacing"]))
            spacing.set(f"{{{W}}}lineRule", "exact")
        if paragraph.get("tabs"):
            tabs = element(props, "tabs")
            for position in paragraph["tabs"]:
                tab = element(tabs, "tab", "left")
                tab.set(f"{{{W}}}pos", str(position))
        run = element(p, "r")
        rp = element(run, "rPr")
        fonts = element(rp, "rFonts")
        for script in ("ascii", "hAnsi", "eastAsia", "cs"):
            fonts.set(f"{{{W}}}{script}", "Liberation Serif")
        element(rp, "lang", "nl-NL")
        element(rp, "sz", paragraph.get("half_points", 22))
        if paragraph.get("bold"):
            element(rp, "b")
        text = ""
        for char in paragraph["text"] + "\0":
            if char in "\t\n\0":
                if text:
                    node = element(run, "t")
                    node.set("{http://www.w3.org/XML/1998/namespace}space", "preserve")
                    node.text = text
                    text = ""
                if char != "\0":
                    element(run, "tab" if char == "\t" else "br")
            else:
                text += char
    section = element(body, "sectPr")
    size = element(section, "pgSz")
    size.set(f"{{{W}}}w", str(case.get("page", {}).get("width", 11906)))
    size.set(f"{{{W}}}h", str(case.get("page", {}).get("height", 16838)))
    margins = element(section, "pgMar")
    for side in ("left", "right", "top", "bottom"):
        margins.set(f"{{{W}}}{side}", str(case.get("page", {}).get("margin", 1440)))
    return ET.tostring(root, encoding="utf-8", xml_declaration=True)


def generate(destination, case_file=None):
    """Stable ZIP metadata makes repeated fixture generation byte reproducible."""
    cases = json.loads((case_file or Path(__file__).with_name("cases.json")).read_text(encoding="utf-8"))
    destination.mkdir(parents=True, exist_ok=True)
    types = b'''<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/><Override PartName="/word/settings.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.settings+xml"/></Types>'''
    rels = b'''<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/></Relationships>'''
    settings = b'''<w:settings xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"><w:defaultTabStop w:val="720"/><w:compat><w:compatSetting w:name="compatibilityMode" w:uri="http://schemas.microsoft.com/office/word" w:val="15"/></w:compat></w:settings>'''
    docrels = b'''<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="settings" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/settings" Target="settings.xml"/></Relationships>'''
    for case in cases:
        if not re.fullmatch(r"[a-z-]+", case["id"]):
            raise ValueError("Unsafe reference case name")
        parts = {"[Content_Types].xml": types, "_rels/.rels": rels,
                 "word/document.xml": document(case), "word/settings.xml": settings,
                 "word/_rels/document.xml.rels": docrels}
        target = destination / (case["id"] + ".docx")
        with ZipFile(target, "w", compression=ZIP_DEFLATED) as archive:
            for name, data in parts.items():
                info = ZipInfo(name, date_time=(2000, 1, 1, 0, 0, 0))
                info.compress_type = ZIP_DEFLATED
                archive.writestr(info, data)
        # Validate the generated package independently of a Word installation.
        with ZipFile(target) as archive:
            if archive.testzip() is not None:
                raise RuntimeError(f"Corrupt package: {target}")
            for name in parts:
                ET.fromstring(archive.read(name))
    print(f"Generated and XML/ZIP-checked {len(cases)} synthetic DOCX inputs in {destination}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("destination", type=Path)
    parser.add_argument("--cases", type=Path)
    args = parser.parse_args()
    generate(args.destination, args.cases)
