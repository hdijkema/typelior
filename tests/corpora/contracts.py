# SPDX-License-Identifier: LGPL-3.0-or-later
"""Exercise real corrupt/stale/escaping fixture failures using private temporary files."""
import copy
from pathlib import Path
import sys
import tempfile
from qualify import manifest,checked_bytes,qualify

def rejects(action):
    try: action()
    except ValueError: return
    raise AssertionError('Expected qualification failure was not raised')

value=manifest(Path(sys.argv[1])); cache=Path(sys.argv[2]); case=value['cases'][0]
data=checked_bytes(cache,case)
wrong=copy.deepcopy(case); wrong['checks'][0]['count']+=1
rejects(lambda: qualify(data,wrong))
with tempfile.TemporaryDirectory(prefix='typelior-corpus-contract-') as name:
    root=Path(name); private=root/'cache'; private.mkdir()
    altered=bytearray(data); altered[-1]^=1; (private/case['filename']).write_bytes(altered)
    rejects(lambda: checked_bytes(private,case))
    outside=root/'outside.docx'; outside.write_bytes(data)
    escaped=copy.deepcopy(case); escaped['filename']='../outside.docx'
    rejects(lambda: checked_bytes(private,escaped))
    changed=copy.deepcopy(value); changed['cases'][0]['filename']='../outside.docx'
    import json
    path=root/'invalid.json'; path.write_text(json.dumps(changed),encoding='utf-8')
    rejects(lambda: manifest(path))
print('PASS fixture guards: altered bytes, wrong semantic expectation and escaping cache/manifest paths reject')
