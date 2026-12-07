# SPDX-License-Identifier: LGPL-3.0-or-later
"""Offline source-hashed Word observation gate; explicitly retain policy differences."""
import hashlib
import json
from pathlib import Path
import runpy
import sys
import tempfile
from pypdf import PdfReader

here=Path(__file__).parent
baseline=json.loads((here/'baselines/word-nested-rows-16.0.20625.json').read_text(encoding='utf-8'))
with tempfile.TemporaryDirectory(prefix='typelior-nested-reference-') as name:
    root=Path(name); runpy.run_path(str(here/'generate-nested-rows.py'))['generate'](root)
    for profile,case in enumerate(baseline['cases']):
        assert hashlib.sha256((root/(case['id']+'.docx')).read_bytes()).hexdigest()==case['input_sha256']
        texts=[''.join(page.extract_text().split()) for page in PdfReader(Path(sys.argv[1])/f'nested-tall-{profile}.pdf').pages]
        joined=''.join(texts)
        assert case['source_lines_once']==61
        for line in range(100,160): assert joined.count(f'Line{line}caf\u00e9')==1
        assert joined.count('FinalText')==1
        for text in texts:
            if 'Line' in text or 'FinalText' in text:
                assert all(text.count(f'Header{level}')==1 for level in range(case['depth']))
        # Word preserves source but does not repeat the nested prefix on every
        # data page. Native deliberately retains its existing all-level policy.
        assert sum(row[-1] for row in case['headers_per_page'])==1
print('PASS source-hashed Word nested observations; native repeats inner headers, Word does not; packing/font parity remains open')
