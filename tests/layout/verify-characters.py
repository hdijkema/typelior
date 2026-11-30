# SPDX-License-Identifier: LGPL-3.0-or-later
"""Inspect actual mixed-character PDF glyph text/fonts/sizes and independent ink."""
import argparse
import json
import math
import subprocess
import unicodedata
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
from pypdf import PdfReader


def verify(directory):
    """Read the production PDF; do not recreate layout or infer proof from metadata."""
    reader = PdfReader(directory / 'characters.pdf')
    assert len(reader.pages) == 1
    seen = {}
    expected = {'bold': ('SerifBold', 11), 'small': ('MonoItalic', 9),
                'large': ('SansBold', 22), 'café': ('SerifBoldItalic', 14)}
    def text_run(text, cm, tm, font, size):
        text = unicodedata.normalize('NFC', text)
        # Cairo can encode Tf=1 and put authored size in Tm. Measure the vertical
        # text vector through both PDF matrices rather than inspecting Tf alone.
        vx, vy = size * tm[2], size * tm[3]
        points_size = math.hypot(cm[0] * vx + cm[2] * vy, cm[1] * vx + cm[3] * vy)
        for word, (face, points) in expected.items():
            if word in text:
                assert face in str(font['/BaseFont']).replace('-', '') and abs(points_size - points) < .01, (word, font, points_size)
                seen[word] = True
    text = reader.pages[0].extract_text(visitor_text=text_run)
    assert all(seen.get(word) for word in expected) and 'cell mixed' in text
    for value in reader.pages[0]['/Resources']['/Font'].get_object().values():
        font = value.get_object()
        assert '/ToUnicode' in font
        face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
        assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
    subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(directory / 'characters.pdf'), str(directory / 'pdf')],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    direct = Image.open(directory / 'direct.ppm').convert('RGB')
    independent = Image.open(directory / 'pdf.png').convert('RGB')
    assert direct.size == independent.size == (600, 400)
    error = sum(ImageStat.Stat(ImageChops.difference(direct, independent)).mean) / 3
    a = direct.convert('L').point(lambda value: 255 if value < 200 else 0).getbbox()
    b = independent.convert('L').point(lambda value: 255 if value < 200 else 0).getbbox()
    assert a and b and max(abs(x - y) for x, y in zip(a, b)) <= 2 and error < 2.5, (a, b, error)
    named = PdfReader(directory / 'named-style.pdf')
    named_sizes = []
    def named_run(text, cm, tm, font, size):
        if text.strip():
            vx, vy = size * tm[2], size * tm[3]
            named_sizes.append(math.hypot(cm[0] * vx + cm[2] * vy, cm[1] * vx + cm[3] * vy))
    named_text = '\n'.join(page.extract_text(visitor_text=named_run) for page in named.pages)
    assert 'style body' in named_text and 'style cell' in named_text and named_sizes
    assert all(abs(size - 22) < .01 for size in named_sizes), named_sizes
    (directory / 'verification.json').write_text(json.dumps({'mixed_words': sorted(seen), 'mean_rgb_error': error,
        'embedded_fonts_and_unicode': True, 'limits': 'Synthetic profile, no Word or cross-platform parity claim.'}, indent=2) + '\n')
    print('PASS actual mixed-word PDF fonts/sizes/Unicode and independent raster ink')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('directory', type=Path)
    verify(parser.parse_args().directory)
