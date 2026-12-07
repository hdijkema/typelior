# SPDX-License-Identifier: LGPL-3.0-or-later
"""Check retained synthetic Word captures offline; never start Word or read user documents."""
import hashlib
import json
from pathlib import Path
import sys
from packages import run


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify(executable, generated, capture):
    evidence = json.loads((capture / "manifest.json").read_text(encoding="utf-8"))
    assert evidence["complete"] and not evidence["docx_save_skipped"]
    assert {case["id"] for case in evidence["cases"]} == {"docx-flow", "docx-tables"}
    for case in evidence["cases"]:
        original = generated / (case["id"] + ".docx")
        saved = capture / (case["id"] + "-word.docx")
        assert digest(original) == case["input_sha256"]
        assert digest(saved) == case["resaved_sha256"]
        run(executable, "compare", original, saved)
    print("PASS strict import after Word", evidence["word_version"], evidence["word_build"], "open/save:", len(evidence["cases"]), "synthetic cases")
    print("This checks semantic interchange, not pagination/pixel fidelity, XSD validation or every Word feature.")


if __name__ == "__main__":
    verify(*(Path(value) for value in sys.argv[1:]))
