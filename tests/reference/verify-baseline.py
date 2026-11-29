# SPDX-License-Identifier: LGPL-3.0-or-later
"""Check reviewed Word observations offline against exact generated inputs."""
import argparse
import hashlib
import json
from pathlib import Path
import runpy


def verify(destination):
    """Never launch Word: compare a reviewed, versioned capture and its source cases."""
    here = Path(__file__).resolve().parent
    runpy.run_path(str(here / "generate.py"))["generate"](destination)
    baseline = json.loads((here / "baselines/word-16.0.20625-observed.json").read_text(encoding="utf-8"))
    cases = json.loads((here / "cases.json").read_text(encoding="utf-8"))
    assert baseline["complete"] and not baseline["pdf_skipped"] and not baseline["docx_save_skipped"]
    assert baseline["binding"] == "pywin32" and baseline["word_build"] == "16.0.20625"
    assert baseline["export_profile"] == {"docx_format": 12, "pdf_format": 17,
                                          "pdf_optimization": "print", "include_doc_properties": False}
    assert len(baseline["cases"]) == len(cases) == 6
    for observed, case in zip(baseline["cases"], cases):
        assert observed["id"] == case["id"]
        actual_hash = hashlib.sha256((destination / (case["id"] + ".docx")).read_bytes()).hexdigest()
        assert actual_hash == observed["input_sha256"].lower(), "Recapture/review changed reference input"
        assert observed["compatibility_mode"] == 15
        assert observed["language_id"] == 1043
        assert abs(observed["width_pt"] - 11906 / 20) < .01
        assert abs(observed["height_pt"] - 16838 / 20) < .01
        assert observed["margins_pt"] == {name: 72.0 for name in
                                         ("TopMargin", "BottomMargin", "LeftMargin", "RightMargin")}
        assert abs(observed["default_tab_pt"] - 36) < .01
        assert len(observed["paragraphs"]) == len(case["paragraphs"])
        for actual, expected in zip(observed["paragraphs"], case["paragraphs"]):
            assert actual["text"].removesuffix("\r").replace("\v", "\n") == expected["text"]
            assert actual["requested_font"] == "Liberation Serif"
            assert actual["font_size_pt"] == expected.get("half_points", 22) / 2
            assert bool(actual["bold"]) == expected.get("bold", False)
            assert abs(actual["space_before_pt"] - expected.get("before", 0) / 20) < .01
            assert abs(actual["space_after_pt"] - expected.get("after", 0) / 20) < .01
            if expected.get("tabs"):
                assert actual["explicit_tabs_pt"] == [tab / 20 for tab in expected["tabs"]]
        assert observed["pages"] == (2 if case["id"] == "page-break" else 1)
    print("PASS six reviewed Word reference inputs; offline validation, no Word invocation")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("destination", type=Path)
    verify(parser.parse_args().destination)
