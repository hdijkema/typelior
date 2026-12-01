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
from pypdf.generic import ContentStream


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
    # Read actual vector output and render it independently; do not reconstruct
    # its text colors, baseline shifts or decoration geometry in this verifier.
    appearance = PdfReader(directory / 'appearance.pdf')
    appearance_text = appearance.pages[0].extract_text()
    assert all(word in appearance_text for word in ('Under', 'Strike', 'Color', 'High'))
    # The high-level visitor can coalesce several Tm changes into one callback.
    # Inspect actual shown-text operators to check each script glyph's matrix.
    appearance_sizes = []
    script_baselines = []
    matrix = [1, 0, 0, 1, 0, 0]
    font_size = 1
    for operands, operator in ContentStream(appearance.pages[0]['/Contents'], appearance).operations:
        if operator == b'Tm': matrix = list(map(float, operands))
        elif operator == b'Tf': font_size = float(operands[1])
        elif operator in (b'Tj', b'TJ'):
            points = font_size * math.hypot(matrix[2], matrix[3])
            appearance_sizes.append(points)
            if abs(points-9.1) < .01: script_baselines.append(matrix[5])
    assert len(script_baselines) == 2 and max(script_baselines)-min(script_baselines) > 5, script_baselines
    assert any(abs(size-9.1) < .01 for size in appearance_sizes), appearance_sizes
    assert any(abs(size-14) < .01 for size in appearance_sizes), appearance_sizes
    subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(directory / 'appearance.pdf'), str(directory / 'appearance-full')],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    direct_appearance = Image.open(directory / 'appearance.ppm').convert('RGB')
    independent_appearance = Image.open(directory / 'appearance-full.png').convert('RGB').crop((0, 0, 600, 400))
    appearance_error = sum(ImageStat.Stat(ImageChops.difference(direct_appearance, independent_appearance)).mean)/3
    assert appearance_error < 1, appearance_error
    rgb = independent_appearance.tobytes()
    yellow = red = 0
    for r, g, b in zip(rgb[0::3], rgb[1::3], rgb[2::3]):
        yellow += r > 240 and g > 240 and b < 30
        red += r > 100 and g < 40 and b < 40
    assert yellow > 30 and red > 10, (yellow, red)
    (directory / 'appearance-verification.json').write_text(json.dumps({
        'mean_rgb_error': appearance_error, 'searchable_text': True,
        'nominal_and_script_point_sizes': sorted(set(round(size, 2) for size in appearance_sizes)),
        'independent_highlight_and_color_pixels': [yellow, red],
        'limits': 'Canonical initial appearance profile; no Word metric/locale/accessibility parity claim.'}, indent=2)+'\n')
    (directory / 'verification.json').write_text(json.dumps({'mixed_words': sorted(seen), 'mean_rgb_error': error,
        'embedded_fonts_and_unicode': True, 'limits': 'Synthetic profile, no Word or cross-platform parity claim.'}, indent=2) + '\n')
    effects = PdfReader(directory / 'font-effects.pdf')
    effects_text = effects.pages[0].extract_text()
    assert 'secret' not in effects_text and 's\u00e9' in effects_text
    # Cairo uses PDF ActualText when one glyph represents different authored
    # scalars. Poppler understands that mapping; pypdf alone ignores ActualText.
    actual_text = subprocess.run(['pdftotext', str(directory / 'font-effects.pdf'), '-'],
                                 check=True, stdout=subprocess.PIPE).stdout.decode('utf-8')
    assert 's\u00e9 \u017f' in actual_text and 'secret' not in actual_text, actual_text
    for index in range(4):
        assert effects_text.count(f'Paint effect {index}') == 1, effects_text
    subprocess.run(['pdftoppm', '-singlefile', '-r', '96', '-png', str(directory / 'font-effects.pdf'), str(directory / 'font-effects')],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    effect_direct = Image.open(directory / 'font-effects.ppm').convert('RGB')
    effect_pdf = Image.open(directory / 'font-effects.png').convert('RGB').crop((0,0,800,1000))
    effect_error = sum(ImageStat.Stat(ImageChops.difference(effect_direct,effect_pdf)).mean)/3
    # Dense 18 pt outlines/patterns expose independent rasterizer antialiasing.
    # Bound geometry separately instead of accepting a shifted high-error image.
    ink_box = lambda image: image.convert('L').point(lambda value: 255 if value < 220 else 0).getbbox()
    assert all(abs(a-b) <= 1 for a,b in zip(ink_box(effect_direct),ink_box(effect_pdf)))
    assert effect_error < 2, effect_error
    blue_pixels = sum(b > 120 and b > r*1.5 and b > g*1.1 for r,g,b in effect_pdf.getdata())
    assert blue_pixels > 100, blue_pixels
    (directory / 'font-effects-verification.json').write_text(json.dumps({
        'mean_rgb_error': effect_error, 'blue_underline_pixels': blue_pixels,
        'original_unicode_retained': True, 'hidden_text_omitted': True,
        'limits': 'Synthetic simple-case/small-cap/paint profile; no locale or Word parity.'},indent=2)+'\n')

    print('PASS actual mixed-word PDF fonts/sizes/Unicode and independent raster ink')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('directory', type=Path)
    verify(parser.parse_args().directory)
