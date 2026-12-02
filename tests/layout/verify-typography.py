# SPDX-License-Identifier: LGPL-3.0-or-later
"""Check production typography PDF matrices, Unicode and independent Poppler ink."""
import json
import math
import subprocess
import sys
import unicodedata
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
from pypdf import PdfReader
from pypdf.generic import ContentStream


def verify(directory):
    """Read actual PDF output, without duplicating Turjan shaping or line layout."""
    pdf = directory / 'typography.pdf'
    reader = PdfReader(pdf)
    assert len(reader.pages) == 1
    page = reader.pages[0]
    assert list(map(float, page.mediabox)) == [0, 0, 450, 600]
    ratios = []
    for operands, operator in ContentStream(page['/Contents'], reader).operations:
        if operator == b'Tm':
            a, b, c, d = map(float, operands[:4])
            ratios.append(math.hypot(a, b) / math.hypot(c, d))
    assert any(abs(value - .8) < .001 for value in ratios), ratios
    assert any(abs(value - 1.25) < .001 for value in ratios), ratios
    for reference in page['/Resources']['/Font'].get_object().values():
        font = reference.get_object()
        assert '/ToUnicode' in font
        face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
        assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
    text = subprocess.check_output(['pdftotext', '-layout', str(pdf), '-']).decode('utf-8')
    lines = unicodedata.normalize('NFC', text).strip().splitlines()
    assert lines == ['Normal AVATAR fi ábc'] + ['Book typography AVATAR fi ábc'] * 6, lines
    subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(pdf), str(directory / 'independent')],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    direct = Image.open(directory / 'typography.ppm').convert('RGB')
    independent = Image.open(directory / 'independent.png').convert('RGB')
    assert direct.size == independent.size == (600, 800)
    error = sum(ImageStat.Stat(ImageChops.difference(direct, independent)).mean) / 3
    a = direct.convert('L').point(lambda value: 255 if value < 200 else 0).getbbox()
    b = independent.convert('L').point(lambda value: 255 if value < 200 else 0).getbbox()
    assert a and b and max(abs(x - y) for x, y in zip(a, b)) <= 2 and error < 1, (a, b, error)
    (directory / 'verification.json').write_text(json.dumps({
        'horizontal_matrix_ratios': ratios, 'mean_rgb_error': error,
        'embedded_fonts_and_unicode': True,
        'limits': 'Synthetic canonical profile; no Word, cross-platform or throughput parity claim.'
    }, indent=2) + '\n', encoding='utf-8')
    print('PASS typography PDF scaling, embedded fonts, Unicode and independent ink')


if __name__ == '__main__':
    verify(Path(sys.argv[1]).resolve())
