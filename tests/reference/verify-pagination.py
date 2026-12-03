# SPDX-License-Identifier: LGPL-3.0-or-later
"""Compare synthetic Word pagination to PDFs emitted by the production engine."""
import argparse
import hashlib
import json
from pathlib import Path
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile
from pypdf import PdfReader

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"


def verify_baseline(destination, engine_directory):
    """Regenerate fixture hashes and compare current engine output without Word."""
    here = Path(__file__).resolve().parent
    baseline = json.loads((here / "baselines/word-pagination-16.0.20625.json").read_text(encoding="utf-8"))
    cases = json.loads((here / "pagination-cases.json").read_text(encoding="utf-8"))
    assert baseline["complete"] and baseline["all_page_text_match"] and baseline["authored_controls_and_docx_text_verified"]
    assert len(baseline["cases"]) == len(cases) == 7
    runpy.run_path(str(here / "generate.py"))["generate"](destination, here / "pagination-cases.json")
    for case, observed in zip(cases, baseline["cases"]):
        assert case["id"] == observed["id"]
        source = destination / (case["id"] + ".docx")
        assert hashlib.sha256(source.read_bytes()).hexdigest() == observed["input_sha256"], "Fixture changed: recapture Word"
        reader = PdfReader(engine_directory / case["engine_pdf"])
        texts = ["".join((page.extract_text() or "").split()) for page in reader.pages]
        assert texts == observed["word_text_by_page"], (case["id"], texts, observed["word_text_by_page"])
        for page in reader.pages:
            assert abs(float(page.mediabox.width) - case["page"]["width"] / 20) < .01
            assert abs(float(page.mediabox.height) - case["page"]["height"] / 20) < .01
    print("PASS seven current engine page boundaries against reviewed Word baseline; no Word invocation")


def verify(word_directory, engine_directory, report_only):
    here = Path(__file__).resolve().parent
    cases = json.loads((here / "pagination-cases.json").read_text(encoding="utf-8"))
    manifest = json.loads((word_directory / "manifest.json").read_text(encoding="utf-8"))
    assert manifest["complete"] and len(manifest["cases"]) == len(cases)
    assert not manifest["pdf_skipped"] and not manifest["docx_save_skipped"]
    paragraph_text = runpy.run_path(str(here / "verify-capture.py"))["paragraph_text"]
    records = []
    for case, observed in zip(cases, manifest["cases"]):
        stem = case["id"]
        assert observed["id"] == stem
        saved = word_directory / (stem + "-word.docx")
        word_pdf = word_directory / (stem + ".pdf")
        engine_pdf = engine_directory / case["engine_pdf"]
        assert hashlib.sha256(saved.read_bytes()).hexdigest() == observed["resaved_sha256"]
        assert hashlib.sha256(word_pdf.read_bytes()).hexdigest() == observed["pdf_sha256"]
        with ZipFile(saved) as archive:
            assert archive.testzip() is None
            body = ET.fromstring(archive.read("word/document.xml")).find(f"{{{W}}}body")
            paragraphs = body.findall(f"{{{W}}}p")
            assert [paragraph_text(p) for p in paragraphs] == [p["text"] for p in case["paragraphs"]]
            for expected, paragraph in zip(case["paragraphs"], paragraphs):
                page_break = paragraph.find(f"{{{W}}}pPr/{{{W}}}pageBreakBefore")
                enabled = page_break is not None and page_break.get(f"{{{W}}}val", "1") in ("1", "true", "on")
                assert enabled == expected.get("page_break_before", False)
        for expected, paragraph in zip(case["paragraphs"], observed["paragraphs"]):
            for flag in ("keep_with_next", "keep_lines", "widow_control"):
                assert paragraph[flag] == (-1 if expected[flag] else 0), (stem, flag, paragraph)
            assert abs(paragraph["line_spacing_pt"] - expected["line_spacing"] / 20) < .001
            assert paragraph["line_spacing_rule"] == 4  # wdLineSpaceExactly.
            assert paragraph["requested_font"] == "Liberation Serif" and paragraph["font_size_pt"] == 11
        readers = [PdfReader(path) for path in (word_pdf, engine_pdf)]
        texts = [["".join((page.extract_text() or "").split()) for page in reader.pages] for reader in readers]
        for reader in readers:
            for page in reader.pages:
                assert abs(float(page.mediabox.width) - case["page"]["width"] / 20) < .01
                assert abs(float(page.mediabox.height) - case["page"]["height"] / 20) < .01
        record = {"id": stem, "input_sha256": observed["input_sha256"],
                  "word_pdf_sha256": observed["pdf_sha256"],
                  "engine_pdf_sha256": hashlib.sha256(engine_pdf.read_bytes()).hexdigest(),
                  "word_pages": len(readers[0].pages), "engine_pages": len(readers[1].pages),
                  "word_text_by_page": texts[0], "engine_text_by_page": texts[1],
                  "page_text_match": texts[0] == texts[1]}
        records.append(record)
        print(("MATCH " if record["page_text_match"] else "DIFFERENCE ") + stem +
              f": Word {record['word_pages']} pages, engine {record['engine_pages']} pages")
    report = {"word_version": manifest["word_version"], "word_build": manifest["word_build"],
              "cases": records, "all_page_text_match": all(r["page_text_match"] for r in records),
              "limits": "Synthetic paragraph page boundaries and authored controls only; no claim of general DOCX, glyph geometry or raster parity."}
    (word_directory / "pagination-comparison.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if not report_only:
        assert report["all_page_text_match"], "Pagination differs; inspect pagination-comparison.json"
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("word_directory", type=Path)
    parser.add_argument("engine_directory", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--report-only", action="store_true")
    mode.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    if args.offline:
        verify_baseline(args.word_directory.resolve(), args.engine_directory.resolve())
    else:
        verify(args.word_directory.resolve(), args.engine_directory.resolve(), args.report_only)
