# SPDX-License-Identifier: LGPL-3.0-or-later
"""Summarize existing owned Word captures; never start or attach to Word."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from xml.etree import ElementTree as ET
from zipfile import ZipFile
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'

def pdf_words(path):
    result=subprocess.run(['pdftotext','-bbox',str(path),'-'],capture_output=True,check=True)
    root=ET.fromstring(result.stdout)
    words=[]
    for word in root.iter('{http://www.w3.org/1999/xhtml}word'):
        words.append({'text':word.text,'x':float(word.get('xMin')),'y':float(word.get('yMin')),'width':float(word.get('xMax'))-float(word.get('xMin'))})
    return words

def table_text(path):
    with ZipFile(path) as package: root=ET.fromstring(package.read('word/document.xml'))
    result=[]
    for p in root.find(f'{{{W}}}body/{{{W}}}tbl').iter(f'{{{W}}}p'):
        result.append(''.join(n.text or '' if n.tag==f'{{{W}}}t' else '\n' if n.tag==f'{{{W}}}br' else '' for n in p.iter()))
    return '\n'.join(result)

def observe(inputs,capture,output):
    manifest=json.loads((capture/'manifest.json').read_text(encoding='utf-8'))
    if not manifest.get('complete'): raise ValueError('Incomplete owned Word capture')
    result={'complete':True,'word_version':manifest['word_version'],'word_build':manifest['word_build'],
        'captured_utc':manifest['captured_utc'],'scope':'Eight fixed-width cell probes; policy observations, not exact font bytes/metrics, DOCX importer or general layout equivalence.','cases':[]}
    for case in manifest['cases']:
        name=case['id']; source=inputs/(name+'.docx'); pdf=capture/(name+'.pdf')
        assert hashlib.sha256(source.read_bytes()).hexdigest()==case['input_sha256']
        words=pdf_words(pdf)
        result['cases'].append({'id':name,'input_sha256':case['input_sha256'],'pdf_sha256':case['pdf_sha256'],
            'pages':case['pages'],'text_preserved':table_text(source)==table_text(capture/(name+'-word.docx')),
            'lines':len({round(w['y'],2) for w in words}),'words':words})
    assert all(c['text_preserved'] for c in result['cases'])
    with output.open('x',encoding='utf-8') as file: json.dump(result,file,ensure_ascii=True,indent=2); file.write('\n')
    print('PASS eight hashed Word observations and resaved source preservation')
if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('inputs',type=Path); parser.add_argument('capture',type=Path); parser.add_argument('output',type=Path)
    args=parser.parse_args(); observe(args.inputs,args.capture,args.output)
