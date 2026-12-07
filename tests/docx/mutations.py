# SPDX-License-Identifier: LGPL-3.0-or-later
"""Deterministic mutation run proving DOCX import/export fails safely on damaged XML."""
import argparse
import io
from pathlib import Path
import random
import re
import subprocess
import zipfile

from packages import run

NUMBERS = ["0", "-1", "2147483647", "-2147483648", "99999999999", "auto", "", "1e9", "0x10", "65536"]
MUTATIONS = 400
SEED = 20261207


def read_parts(path):
    with zipfile.ZipFile(path) as archive:
        return {name: archive.read(name) for name in archive.namelist()}


def write_parts(parts):
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, data in parts.items():
            archive.writestr(name, data)
    return output.getvalue()


def mutate(generator, xml):
    """Return one damaged copy: altered numbers, removed/duplicated nodes, flipped bytes or deep nesting."""
    text = xml.decode("utf-8", "replace")
    kind = generator.choice(["number", "number", "drop", "duplicate", "flip", "truncate", "swap", "deep"])
    if kind == "number":
        spots = list(re.finditer(r'="(-?\d+)"', text))
        if spots:
            spot = generator.choice(spots)
            return (text[:spot.start(1)] + generator.choice(NUMBERS) + text[spot.end(1):]).encode()
    elif kind == "drop":
        spots = list(re.finditer(r"<w:[A-Za-z]+[^<>]*?/>", text))
        if spots:
            spot = generator.choice(spots)
            return (text[:spot.start()] + text[spot.end():]).encode()
    elif kind == "duplicate":
        spots = list(re.finditer(r"<w:(p|tc|tr|tbl)>.*?</w:\1>", text, re.S))
        if spots:
            spot = generator.choice(spots)
            return (text[:spot.end()] + spot.group(0) * generator.randint(1, 3) + text[spot.end():]).encode()
    elif kind == "flip":
        data = bytearray(xml)
        for _ in range(generator.randint(1, 6)):
            data[generator.randrange(len(data))] = generator.randrange(256)
        return bytes(data)
    elif kind == "truncate":
        return xml[: generator.randrange(1, len(xml))]
    elif kind == "swap":
        spots = list(re.finditer(r'w:(?:val|w|type|fill|color)="[^"]*"', text))
        if len(spots) > 1:
            first, second = sorted(generator.sample(spots, 2), key=lambda spot: spot.start())
            return (text[:first.start()] + second.group(0) + text[first.end():second.start()] +
                    first.group(0) + text[second.end():]).encode()
    elif kind == "deep":
        at = text.find("<w:body>")
        if at >= 0:
            at += len("<w:body>")
            return (text[:at] + "<w:tbl><w:tr><w:tc>" * generator.choice([200, 5000]) + text[at:]).encode()
    return xml


def qualify(executable, folder, corpus=None, count=MUTATIONS, seed=SEED):
    """Every outcome must be success, a structured rejection or an unsupported report; never a crash/hang."""
    folder.mkdir(parents=True, exist_ok=True)
    run(executable, folder / "native")
    seeds = [folder / "native/docx-tables.docx", folder / "native/docx-flow.docx"]
    if corpus:
        seeds += sorted(Path(corpus).glob("*.docx"))
    generator = random.Random(seed)
    outcomes = {}
    for index in range(count):
        parts = read_parts(generator.choice(seeds))
        names = [name for name in parts if name.endswith(".xml") and "rels" not in name and "Content" not in name]
        target = generator.choice(names)
        parts[target] = mutate(generator, parts[target])
        sample = folder / f"mutation-{index}.docx"
        sample.write_bytes(write_parts(parts))
        # Alternate strict import with lossy import followed by export of the accepted model.
        arguments = ["inspect", sample] + ([folder / "mutated-output.docx", "lossy"] if index % 2 else [])
        try:
            result = subprocess.run([str(executable), *map(str, arguments)], capture_output=True, timeout=20)
        except subprocess.TimeoutExpired:
            raise AssertionError(f"Mutation {index} timed out: {sample}") from None
        structured = result.returncode in (0, 1) or (result.returncode == 3 and b"UNSUPPORTED" in result.stdout)
        if not structured:
            raise AssertionError(f"Mutation {index} ({target}) exited {result.returncode}: {sample}\n{result.stderr[:300]!r}")
        outcomes[result.returncode] = outcomes.get(result.returncode, 0) + 1
        sample.unlink()
    print(f"PASS {count} damaged-XML imports/exports failed safely (seed {seed}); exit codes {sorted(outcomes.items())}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--corpus", type=Path, help="optional pre-fetched pinned fixture cache")
    parser.add_argument("--count", type=int, default=MUTATIONS)
    parser.add_argument("--seed", type=int, default=SEED)
    arguments = parser.parse_args()
    qualify(arguments.executable, arguments.folder, arguments.corpus, arguments.count, arguments.seed)
