# SPDX-License-Identifier: LGPL-3.0-or-later
"""Measure produced PDF word positions and independently rasterize every rule."""
import json
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
from pypdf import PdfReader


def verify(directory):
    """Use Poppler coordinates/pixels; never recompute font shaping or line boxes."""
    reports = []
    for case in json.loads((directory / 'spacing.json').read_text(encoding='utf-8')):
        name = case['name']
        pdf = directory / (name + '.pdf')
        reader = PdfReader(pdf)
        assert len(reader.pages) == 1 and 'Ag' in reader.pages[0].extract_text()
        for reference in reader.pages[0]['/Resources']['/Font'].get_object().values():
            font = reference.get_object()
            assert '/ToUnicode' in font
            face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
            assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
        bbox = subprocess.check_output(['pdftotext', '-bbox', str(pdf), '-'])
        words = [word for word in ET.fromstring(bbox).iter() if word.tag.endswith('}word') and word.text == 'Ag']
        assert len(words) == 2, (name, bbox)
        delta = float(words[1].attrib['yMin']) - float(words[0].attrib['yMin'])
        assert abs(delta - case['baseline_points']) < .02, (name, delta, case)
        subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(pdf), str(directory / (name + '-pdf'))],
                       check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        direct = Image.open(directory / (name + '.ppm')).convert('RGB')
        independent = Image.open(directory / (name + '-pdf.png')).convert('RGB')
        assert direct.size == independent.size == (600, 800)
        error = sum(ImageStat.Stat(ImageChops.difference(direct, independent)).mean) / 3
        assert error < .15, (name, error)
        reports.append({'rule': name, 'baseline_points': delta, 'mean_rgb_error': error})
    (directory / 'verification.json').write_text(json.dumps(reports, indent=2) + '\n', encoding='utf-8')
    print('PASS six PDF baseline distances, embedded Unicode fonts and independent raster/clipping')


if __name__ == '__main__':
    verify(Path(sys.argv[1]).resolve())
