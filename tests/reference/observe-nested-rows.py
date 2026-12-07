# SPDX-License-Identifier: LGPL-3.0-or-later
"""Record owned Word PDF/header observations; never launch or attach to Word."""
import argparse
import hashlib
import json
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZipFile
from pypdf import PdfReader
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'

def observe(source,capture,destination):
    """Verify input/output identities and canonical sources before writing a fresh baseline."""
    manifest=json.loads((capture/'manifest.json').read_text(encoding='utf-8'))
    assert manifest['complete'] and len(manifest['cases'])==2
    result={'word_version':manifest['word_version'],'word_build':manifest['word_build'],
            'captured_utc':manifest['captured_utc'],'scope':'Source conservation and nested header policy; not exact page/font parity.',
            'cases':[]}
    for case in manifest['cases']:
        stem=case['id']; depth=2 if stem=='nested-tall' else 3
        for path,key in [(source/(stem+'.docx'),'input_sha256'),(capture/(stem+'-word.docx'),'resaved_sha256'),(capture/(stem+'.pdf'),'pdf_sha256')]:
            assert hashlib.sha256(path.read_bytes()).hexdigest()==case[key]
        with ZipFile(capture/(stem+'-word.docx')) as package:
            root=ET.fromstring(package.read('word/document.xml'))
        saved=''.join(node.text or '' for node in root.iter(f'{{{W}}}t'))
        texts=[''.join(page.extract_text().split()) for page in PdfReader(capture/(stem+'.pdf')).pages]
        joined=''.join(texts)
        for line in range(100,160):
            value=f'Line{line}caf\u00e9'
            assert joined.count(value)==1 and ''.join(saved.split()).count(value)==1
        assert joined.count('FinalText')==1
        result['cases'].append({'id':stem,'depth':depth,'input_sha256':case['input_sha256'],
                                'resaved_sha256':case['resaved_sha256'],'pdf_sha256':case['pdf_sha256'],
                                'pages':len(texts),'source_lines_once':61,
                                'headers_per_page':[[text.count(f'Header{level}') for level in range(depth)] for text in texts]})
    with destination.open('x',encoding='utf-8') as output: output.write(json.dumps(result,indent=2)+'\n')
    print('PASS owned Word nested source/PDF observations; inner header repetition differs from native policy')

if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('source',type=Path); parser.add_argument('capture',type=Path); parser.add_argument('destination',type=Path)
    args=parser.parse_args(); observe(args.source,args.capture,args.destination)
