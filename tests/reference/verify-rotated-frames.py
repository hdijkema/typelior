# SPDX-License-Identifier: LGPL-3.0-or-later
"""Offline Word column-break oracle; optional observation of owned captures."""
import argparse
import hashlib
import json
from pathlib import Path
from pypdf import PdfReader


def columns(path):
    """Compose PDF text/current matrices; retain actual quarter-turn column order."""
    reader = PdfReader(path)
    if len(reader.pages) != 1:
        raise ValueError('Rotated reference must stay on one page: ' + str(path))
    result = []
    fonts = set()

    def visit(text, current, matrix, font, size):
        if not text.strip():
            return
        a = matrix[0] * current[0] + matrix[1] * current[2]
        b = matrix[0] * current[1] + matrix[1] * current[3]
        if abs(a) > .001 or abs(b) < .001:
            return
        x = matrix[4] * current[0] + matrix[5] * current[2] + current[4]
        y = matrix[4] * current[1] + matrix[5] * current[3] + current[5]
        if font:
            fonts.add(str(font.get('/BaseFont', 'unknown')))
        text = ' '.join(text.split())
        if result and abs(result[-1]['x'] - x) < .01:
            result[-1]['text'] += ' ' + text
        else:
            result.append({'text': text, 'x': x, 'y': y})

    reader.pages[0].extract_text(visitor_text=visit)
    if not result:
        raise ValueError('Missing actual rotated PDF text: ' + str(path))
    return result, sorted(fonts)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def observe(native, capture, destination):
    """Write new metadata only from complete owned Word inputs and matching PDFs."""
    manifest = json.loads((capture / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest.get('complete') and len(manifest['cases']) == 8
    result = {'complete': True, 'word_version': manifest['word_version'],
              'word_build': manifest['word_build'], 'captured_utc': manifest['captured_utc'],
              'scope': 'Seven peer-height and one compact auto-row column-break controls. Full font, border and clipped long-row parity remains separate.',
              'cases': []}
    for case in manifest['cases']:
        name = case['id']
        assert digest(native / (name + '.docx')) == case['input_sha256'], name
        assert digest(capture / (name + '.pdf')) == case['pdf_sha256'], name
        expected, word_fonts = columns(capture / (name + '.pdf'))
        actual, native_fonts = columns(native / (name + '.pdf'))
        assert [c['text'] for c in expected] == [c['text'] for c in actual], name
        if name == 'compact-auto-short':
            result['compact_auto_control'] = {'id': name, 'input_sha256': case['input_sha256'],
                'pdf_sha256': case['pdf_sha256'], 'captured_utc': case.get('captured_utc', manifest['captured_utc']),
                'word_version': manifest['word_version'], 'word_build': manifest['word_build'],
                'word_columns': expected, 'word_fonts': word_fonts, 'word_inline_extent_twips': 300,
                'native_columns': actual, 'native_fonts': native_fonts,
                'known_origin_delta_twips': [[(w['x']-n['x'])*20, (w['y']-n['y'])*20] for w,n in zip(expected,actual)],
                'scope': 'Source-hashed compact five-column text only; border/origin/font differences remain open.'}
            continue
        result['cases'].append({'id': name, 'input_sha256': case['input_sha256'],
            'pdf_sha256': case['pdf_sha256'], 'word_columns': expected,
            'native_columns': actual, 'word_fonts': word_fonts, 'native_fonts': native_fonts,
            'known_origin_delta_twips': [[(w['x']-n['x'])*20, (w['y']-n['y'])*20]
                                         for w, n in zip(expected, actual)]})
    assert len(result['cases']) == 7 and 'compact_auto_control' in result
    with destination.open('x', encoding='utf-8') as file:
        json.dump(result, file, ensure_ascii=True, indent=2)
        file.write('\n')
    print('PASS eight owned Word/native column-break observations; metric deltas retained')


def verify(native, baseline):
    """Check production-export hashes and exact observed Word text column breaks."""
    reference = json.loads(baseline.read_text(encoding='utf-8'))
    assert reference['complete'] and len(reference['cases']) == 7
    for case in reference['cases']:
        name = case['id']
        assert digest(native / (name + '.docx')) == case['input_sha256'], name
        actual, fonts = columns(native / (name + '.pdf'))
        assert [c['text'] for c in actual] == [c['text'] for c in case['word_columns']], name
        assert fonts == case['native_fonts'], name
        for column, word, delta in zip(actual, case['word_columns'], case['known_origin_delta_twips']):
            assert abs((word['x']-column['x'])*20-delta[0]) < .02, name
            assert abs((word['y']-column['y'])*20-delta[1]) < .02, name
    compact=reference['compact_auto_control']
    name=compact['id']
    assert digest(native / (name+'.docx')) == compact['input_sha256'], name
    actual, fonts = columns(native / (name+'.pdf'))
    assert [c['text'] for c in actual] == [c['text'] for c in compact['word_columns']], name
    assert fonts == compact['native_fonts'], name
    for column, word, delta in zip(actual,compact['word_columns'],compact['known_origin_delta_twips']):
        assert abs((word['x']-column['x'])*20-delta[0]) < .02, name
        assert abs((word['y']-column['y'])*20-delta[1]) < .02, name
    print('PASS compact auto-height source-hashed Word five-column control, offline')
    print('PASS seven source-hashed Word rotated-column break controls, offline')
    print('KNOWN: font/row-border geometry deltas and standalone rotated auto-height remain open.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('native', type=Path)
    parser.add_argument('--capture', type=Path)
    parser.add_argument('--baseline', type=Path, default=Path(__file__).parent / 'baselines/word-rotated-frames-16.0.20625.json')
    args = parser.parse_args()
    if args.capture:
        observe(args.native, args.capture, args.baseline)
    else:
        verify(args.native, args.baseline)
