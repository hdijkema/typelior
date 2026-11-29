# SPDX-License-Identifier: LGPL-3.0-or-later
"""Explicit test provisioning: make a renamed Latin-only face for fallback tests."""
import argparse
import hashlib
import json
from pathlib import Path

import fontTools
from fontTools import subset
from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
from fontTools.ttLib import TTFont


def generate(source, destination):
    """Use FontTools' parser/subsetter; keep originals and all tests synthetic."""
    if source.resolve() == destination.resolve():
        raise ValueError("The generated subset must not overwrite the source font")
    content = source.read_bytes()
    expected = "058ea80864aef09a23f45cbec2bb5400bc3dfbdea01c3f10538a21fcb497fb74"
    assert hashlib.sha256(content).hexdigest() == expected, "Unqualified source font"
    font = TTFont(source, recalcTimestamp=False)
    fi = font.getBestCmap()[0xFB01]
    options = subset.Options()
    options.recalc_timestamp = False
    worker = subset.Subsetter(options=options)
    worker.populate(unicodes=range(32, 127), glyphs=[fi])
    worker.subset(font)
    for record in font["name"].names:
        if record.nameID in (1, 2, 3, 4, 6, 16, 17):
            label = "TypeliorTestLatin-Regular" if record.nameID == 6 else "Typelior Test Latin"
            record.string = label.encode(record.getEncoding())
    caret = font["hmtx"].metrics[fi][0] // 3
    addOpenTypeFeaturesFromString(font,
        f"feature liga {{ sub f i by {fi}; }} liga; table GDEF {{ LigatureCaretByPos {fi} {caret}; }} GDEF;")
    destination.parent.mkdir(parents=True, exist_ok=True)
    font.save(destination)
    del font["GDEF"]
    no_carets = destination.with_name(destination.stem + "-no-carets.ttf")
    font.save(no_carets)
    font.close()
    manifest = {"source_sha256": expected, "output_sha256": hashlib.sha256(destination.read_bytes()).hexdigest(),
                "no_carets_sha256": hashlib.sha256(no_carets.read_bytes()).hexdigest(), "fi_caret_design_units": caret,
                "fonttools": fontTools.__version__, "scope": "Renamed ASCII-only synthetic test artifact, not a bundled production font"}
    destination.with_suffix(".json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print("Generated renamed Latin-only test font:", destination)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    generate(args.source, args.destination)
