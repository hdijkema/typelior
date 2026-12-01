# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent actual system-font PDF text/size/embedding and raster check."""
import argparse
import math
import re
import subprocess
from pathlib import Path
from pypdf import PdfReader
from PIL import Image, ImageChops, ImageStat

def verify_text(path):
    reader = PdfReader(path)
    seen = {}
    def run(text, cm, tm, font, size):
        # Nominal em height is perpendicular to the transformed baseline; the
        # slanted Y vector is longer and must not inflate an oblique point size.
        xx, xy = size*(cm[0]*tm[0] + cm[2]*tm[1]), size*(cm[1]*tm[0] + cm[3]*tm[1])
        yx, yy = size*(cm[0]*tm[2] + cm[2]*tm[3]), size*(cm[1]*tm[2] + cm[3]*tm[3])
        baseline = math.hypot(xx, xy)
        points = abs(xx*yy - xy*yx) / baseline if baseline else 0
        for word, expected in [('Regular:', 12), ('Bold:', 14), ('Italic:', 16), ('BoldItalic:', 18)]:
            if re.search(r'(?<!\w)' + re.escape(word), text):
                assert abs(points - expected) < .01, (word, points)
                if path.stem == 'synthetic':
                    shear = (xx*yx + xy*yy) / baseline / points
                    wanted = 0x0366A / 65536 if 'Italic:' in word else 0
                    assert abs(shear - wanted) < .00001, (word, 'oblique matrix', shear)
                seen[word] = str(font['/BaseFont'])
    text = '\n'.join(page.extract_text(visitor_text=run) for page in reader.pages)
    assert len(seen) == 4 and len(set(seen.values())) == 4 and 'café' in text, seen
    for page in reader.pages:
        for item in page['/Resources']['/Font'].get_object().values():
            font = item.get_object()
            assert '/ToUnicode' in font
            face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
            assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
    print('PASS embedded Unicode PDF and point sizes', path.name, seen)

def verify(directory):
    report = dict(line.split('=', 1) for line in (directory / 'report.txt').read_text().splitlines())
    fixtures = [('os-fonts', 'direct'), ('synthetic', 'synthetic')]
    if report['century'] == '1':
        fixtures.append(('century', 'century'))
    for stem, _ in fixtures:
        verify_text(directory / (stem + '.pdf'))
    if report['variable'] == '1':
        fixtures.append(('variable', 'variable'))
    for stem, raster in fixtures:
        subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(directory / (stem + '.pdf')), str(directory / stem)], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        actual = Image.open(directory / (stem + '.png')).convert('RGB')
        expected = Image.open(directory / (raster + '.ppm')).convert('RGB')
        assert actual.size == expected.size
        error = sum(ImageStat.Stat(ImageChops.difference(actual, expected)).mean) / 3
        limit = 1 if stem in ('synthetic', 'century') else 3
        assert error < limit, (stem, error)
        print(f'PASS independent {stem} PDF raster mean RGB error {error:.3f}/255')

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('directory', type=Path)
    verify(parser.parse_args().directory)
