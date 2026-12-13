# SPDX-License-Identifier: LGPL-3.0-or-later
"""Offline external-fixture qualification; no engine compatibility score or Word invocation."""
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
from xml.etree import ElementTree as ET
from zipfile import ZipFile

W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
MAX_BYTES=16*1024*1024

def manifest(path):
    """Accept only the named offline stages and unique safe cache entries."""
    value=json.loads(path.read_text(encoding='utf-8'))
    if value['version']!=1 or value['stage'] not in ('fixture-qualification','word-compatibility-target'): raise ValueError('Unknown corpus stage')
    seen=set()
    for entry in [value['notice'],*value['cases']]:
        if not re.fullmatch(r'[A-Za-z0-9._-]+',entry['filename']) or entry['filename'] in seen: raise ValueError('Unsafe/duplicate cache name')
        if not re.fullmatch(r'[a-f0-9]{64}',entry['sha256']) or not 0<entry['size']<=MAX_BYTES: raise ValueError('Invalid fixture identity')
        seen.add(entry['filename'])
    if len({case['id'] for case in value['cases']})!=len(value['cases']): raise ValueError('Duplicate case id')
    return value

def checked_bytes(cache,entry):
    """Read only an in-cache file with the exact admitted size and SHA256."""
    path=(cache/entry['filename']).resolve()
    if not path.is_relative_to(cache.resolve()): raise ValueError('Cache entry escapes its explicit directory')
    if path.stat().st_size!=entry['size']: raise ValueError('Fixture size mismatch: '+entry['filename'])
    data=path.read_bytes()
    if hashlib.sha256(data).hexdigest()!=entry['sha256']: raise ValueError('Fixture SHA256 mismatch: '+entry['filename'])
    return data

def qualify(data,case):
    """Check bounded OOXML packaging and retained feature assertions, without extraction."""
    with ZipFile(io.BytesIO(data)) as package:
        parts=package.infolist(); names=[part.filename for part in parts]
        if len(parts)>512 or len(set(names))!=len(names) or sum(part.file_size for part in parts)>MAX_BYTES: raise ValueError('Invalid/excessive package parts')
        for name in names:
            path=PurePosixPath(name)
            if path.is_absolute() or '..' in path.parts or '\\' in name: raise ValueError('Unsafe package part name')
        if any(name.lower().endswith('vbaproject.bin') for name in names): raise ValueError('Macro content outside fixture profile')
        if package.testzip() is not None: raise ValueError('Invalid package CRC')
        content=ET.fromstring(package.read('[Content_Types].xml'))
        if not any(node.get('PartName')=='/word/document.xml' and node.get('ContentType')=='application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml' for node in content): raise ValueError('Missing Word main content type')
        relationships=ET.fromstring(package.read('_rels/.rels'))
        if not any(node.get('Type','').endswith('/officeDocument') and node.get('Target')=='word/document.xml' and node.get('TargetMode')!='External' for node in relationships): raise ValueError('Missing internal Word document relationship')
        root=ET.fromstring(package.read('word/document.xml'))
        for check in case['checks']:
            found=root.findall(check['xpath'],{'w':W})
            if 'count' in check and len(found)!=check['count']: raise ValueError('Fixture node count mismatch: '+check['xpath'])
            if 'attributes' in check:
                expected=check['attributes']
                if len(found)!=len(expected): raise ValueError('Fixture property count mismatch: '+check['xpath'])
                for node,values in zip(found,expected):
                    if any(node.get('{'+W+'}'+key)!=value for key,value in values.items()): raise ValueError('Fixture property mismatch: '+check['xpath'])

if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('manifest',type=Path); parser.add_argument('cache',type=Path); parser.add_argument('--case',required=True)
    args=parser.parse_args(); value=manifest(args.manifest)
    if value['stage']!='fixture-qualification': raise ValueError('Run the Word-target import campaign for this manifest')
    checked_bytes(args.cache,value['notice'])
    selected=[case for case in value['cases'] if case['id']==args.case]
    if len(selected)!=1: raise ValueError('Unknown fixture case')
    qualify(checked_bytes(args.cache,selected[0]),selected[0])
    print('PASS fixture qualification:',args.case,'(engine DOCX import/export/render not executed)')
