# SPDX-License-Identifier: LGPL-3.0-or-later
"""Offline checks against reviewed Word policy observations; no Word required."""
import argparse
import hashlib
import json
from pathlib import Path
import runpy
import tempfile
HERE=Path(__file__).parent

def verify(native,baseline):
    observed=json.loads(baseline.read_text(encoding='utf-8')); assert observed['complete']
    word={c['id']:c for c in observed['cases']}; assert len(word)==8 and all(c['text_preserved'] for c in word.values())
    with tempfile.TemporaryDirectory(prefix='typelior-option-inputs-') as folder:
        inputs=Path(folder); runpy.run_path(str(HERE/'generate-cell-options.py'))['generate'](inputs)
        for name,c in word.items(): assert hashlib.sha256((inputs/(name+'.docx')).read_bytes()).hexdigest()==c['input_sha256']
    pdf_words=runpy.run_path(str(HERE/'observe-cell-options.py'))['pdf_words']
    actual={name:pdf_words(native/(name+'.pdf')) for name in word}
    lines=lambda values:len({round(w['y'],2) for w in values})
    for name in ['wrap-long','fit-long','fit-short','plain-short','fit-break','margin-inherited','margin-explicit']:
        assert lines(actual[name])==word[name]['lines'],name
        assert ''.join(w['text'] for w in actual[name])==''.join(w['text'] for w in word[name]['words']),name
    for records in [actual,{name:c['words'] for name,c in word.items()}]:
        fitted=records['fit-short']; plain=records['plain-short']
        assert [w['text'] for w in fitted]==list('Short'),fitted
        assert abs(sum(w['width'] for w in fitted)-plain[0]['width'])<.08,'Expansion distorted natural glyph widths'
        extent=max(w['x']+w['width'] for w in fitted)-fitted[0]['x']
        assert extent>plain[0]['width']*2,'Short text did not expand through spacing'
        assert records['fit-long'][0]['width']<records['wrap-long'][0]['width']/2,'Long fit lost compression'
        delta=records['margin-explicit'][0]['x']-records['margin-inherited'][0]['x']
        assert abs(delta-11)<.12,'Explicit left margin did not override table default'
    # This is an explicit known difference, not a passing claim of noWrap parity.
    assert lines(actual['nowrap-long'])==1 and word['nowrap-long']['lines']==5
    print('PASS Word policy: short fit uses natural glyphs plus spacing; long compression, LF, wrapping and margins')
    print('KNOWN DIFFERENCE: Word fixed-width noWrap still wraps; native no-wrap remains strict')
if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('native',type=Path); parser.add_argument('--baseline',type=Path,default=HERE/'baselines/word-cell-options-16.0.20625.json')
    args=parser.parse_args(); verify(args.native,args.baseline)
