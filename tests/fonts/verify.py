# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent actual system-font PDF text/size/embedding and raster check."""
import argparse
import math
import re
import subprocess
from pathlib import Path
from pypdf import PdfReader
from PIL import Image, ImageChops, ImageStat

def verify(directory):
    report = dict(line.split('=', 1) for line in (directory / 'report.txt').read_text().splitlines())
    reader = PdfReader(directory / 'os-fonts.pdf')
    seen = {}
    def run(text, cm, tm, font, size):
        x, y = size * tm[2], size * tm[3]
        points = math.hypot(cm[0]*x + cm[2]*y, cm[1]*x + cm[3]*y)
        for word, expected in [('Regular:', 12), ('Bold:', 14), ('Italic:', 16), ('BoldItalic:', 18)]:
            if re.search(r'(?<!\w)' + re.escape(word), text):
                assert abs(points - expected) < .01, (word, points)
                seen[word] = str(font['/BaseFont'])
    text = '\n'.join(page.extract_text(visitor_text=run) for page in reader.pages)
    assert len(seen) == 4 and len(set(seen.values())) == 4 and 'café' in text, seen
    for page in reader.pages:
        for item in page['/Resources']['/Font'].get_object().values():
            font = item.get_object()
            assert '/ToUnicode' in font
            face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
            assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
    for stem, raster in [('os-fonts', 'direct')] + ([('variable', 'variable')] if report['variable'] == '1' else []):
        subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(directory / (stem + '.pdf')), str(directory / stem)], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        actual = Image.open(directory / (stem + '.png')).convert('RGB')
        expected = Image.open(directory / (raster + '.ppm')).convert('RGB')
        assert actual.size == expected.size
        error = sum(ImageStat.Stat(ImageChops.difference(actual, expected)).mean) / 3
        assert error < 3, (stem, error)
        print(f'PASS independent {stem} PDF raster mean RGB error {error:.3f}/255')
    print('PASS actual OS family four faces, embedded Unicode PDF and point sizes', seen)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('directory', type=Path)
    verify(parser.parse_args().directory)
