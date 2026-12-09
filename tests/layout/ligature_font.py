# SPDX-License-Identifier: LGPL-3.0-or-later
"""Generate a renamed, test-only GSUB fixture from the existing SIL-OFL font."""
import hashlib
import json
from pathlib import Path
import sys
from copy import deepcopy
from fontTools.ttLib import TTFont
from fontTools.feaLib.builder import addOpenTypeFeaturesFromString


def build(source, destination):
    original = hashlib.sha256(source.read_bytes()).hexdigest()
    font = TTFont(source, recalcTimestamp=False)
    # Respect the upstream reserved family names. All artwork remains upstream;
    # only synthetic feature routing and fixture names differ, locally in build/.
    names = {1: 'Typelior Ligature Fixture', 2: 'Regular',
             3: 'TypeliorLigatureFixture-1', 4: 'Typelior Ligature Fixture Regular',
             6: 'TypeliorLigatureFixture', 16: 'Typelior Ligature Fixture', 17: 'Regular'}
    for record in font['name'].names:
        if record.nameID in names:
            record.string = names[record.nameID].encode(record.getEncoding(), errors='replace')
    if 'DSIG' in font:
        del font['DSIG']
    # Distinct glyph IDs avoid ambiguous PDF ToUnicode mappings when this
    # deliberately synthetic font routes different pairs to similar outlines.
    order = font.getGlyphOrder()
    for source_name, target_name in [('fi', 'fixture_hlig'), ('fl', 'fixture_dlig')]:
        font['glyf'].glyphs[target_name] = deepcopy(font['glyf'][source_name])
        font['hmtx'].metrics[target_name] = font['hmtx'].metrics[source_name]
        order.append(target_name)
    font.setGlyphOrder(order)
    font['maxp'].numGlyphs = len(order)
    addOpenTypeFeaturesFromString(font, '''
        languagesystem DFLT dflt;
        feature liga { sub f i by fi; } liga;
        feature clig { sub f l by fl; } clig;
        feature hlig { sub f f by fixture_hlig; } hlig;
        feature dlig { sub s t by fixture_dlig; } dlig;
    ''')
    destination.parent.mkdir(parents=True, exist_ok=True)
    font.save(destination)
    font.close()
    assert hashlib.sha256(source.read_bytes()).hexdigest() == original
    destination.with_suffix('.json').write_text(json.dumps({
        'scope': 'Synthetic feature routing, not a production font or Word reference',
        'source_sha256': original,
        'fixture_sha256': hashlib.sha256(destination.read_bytes()).hexdigest(),
    }, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    build(Path(sys.argv[1]).resolve(strict=True), Path(sys.argv[2]).resolve())
