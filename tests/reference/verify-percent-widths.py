# SPDX-License-Identifier: LGPL-3.0-or-later
"""Verify native PDF/OPC and retained Word measurements without starting Word."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET
import zipfile

W = '{http://schemas.openxmlformats.org/wordprocessingml/2006/main}'


def words(path):
    result = subprocess.run(['pdftotext', '-bbox', str(path), '-'], capture_output=True,
                            encoding='utf-8', check=True, timeout=20)
    root = ET.fromstring(result.stdout[result.stdout.index('<html'):])
    selected = [n for n in root.iter() if n.tag.endswith('word') and n.text in ('Alpha', 'Beta')]
    assert len(selected) == 2, path
    return {n.text: float(n.get('xMin')) * 20 for n in selected}


def verify(folder):
    """Keep the measured border gap visible; do not convert it to claimed parity."""
    baseline = json.loads((Path(__file__).parent / 'baselines/word-percent-widths-16.0.20625.json').read_text(encoding='utf-8'))
    native = {case['id']: case for case in json.loads((folder / 'geometry.json').read_text(encoding='utf-8'))}
    assert baseline['complete'] and len(native) == len(baseline['cases']) == 11
    for case in baseline['cases']:
        name = case['id']
        source = folder / (name + '.docx')
        assert hashlib.sha256(source.read_bytes()).hexdigest() == case['input_sha256'], name
        assert case['compatibility_mode'] == 15 and case['pages'] == 1, name
        with zipfile.ZipFile(source) as archive:
            settings = ET.fromstring(archive.read('word/settings.xml'))
            assert settings.find(f'.//{W}compatSetting').get(W + 'val') == '15', name
            document = ET.fromstring(archive.read('word/document.xml'))
            grid = document.findall(f'.//{W}tblGrid')[-1]
            width = sum(int(n.get(W + 'w')) for n in grid)
        geometry = native[name]
        assert abs(width - geometry['width']) < 2, name
        coordinates = words(folder / (name + '.pdf'))
        assert abs(coordinates['Alpha'] - geometry['alpha_left']) < .15, name
        assert abs(coordinates['Beta'] - geometry['beta_left']) < .15, name
        # Exact retained deltas guard the current limitation, rather than a loose
        # tolerance that would accept another change to the percentage basis.
        assert abs(sum(case['grid_widths']) - geometry['width'] - case['known_width_delta']) < .01, name
        assert abs(case['word_alpha_left'] - geometry['alpha_left'] - case['known_alpha_delta']) < .01, name
        assert abs(case['word_beta_left'] - geometry['beta_left'] - case['known_beta_delta']) < .01, name
    print('PASS 11 synthetic native PDF/OPC and retained Word percentage-width measurements')
    print('KNOWN: outer-border grid-width deltas reach 10 twips; text-origin deltas remain recorded per case.')
    print('No Word process, physical-input, pagination or general DOCX fidelity claim.')


if __name__ == '__main__':
    verify(Path(sys.argv[1]))
