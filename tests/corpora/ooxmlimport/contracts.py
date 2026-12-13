# SPDX-License-Identifier: LGPL-3.0-or-later
"""Prove gaps cannot be blessed into passing tests; use private synthetic state."""
import hashlib
import json
from pathlib import Path
import tempfile
from zipfile import ZipFile
from campaign import evaluate, references, text_digest, W


def require(value, message):
    if not value:
        raise AssertionError(message)


with tempfile.TemporaryDirectory(prefix='typelior-word-target-') as name:
    root = Path(name)
    cache, output = root / 'cache', root / 'results'
    cache.mkdir()
    data = b'Owned fixture bytes; the mocked consumer never opens a package.'
    (cache / 'owned.docx').write_bytes(data)
    case = {'id': 'owned', 'filename': 'owned.docx', 'sha256': hashlib.sha256(data).hexdigest(), 'size': len(data)}
    word = {'version': 1, 'cases': {'owned': {'input_sha256': case['sha256'], 'status': 'accepted', 'readonly_open': True}}}
    for code in (1, 3, 0xC0000005, 'timeout'):
        def reject(executable, arguments):
            return {'returncode': code, 'diagnostic_codes': ['some-feature'] if code == 3 else [], 'stdout': '', 'stderr': ''}
        result = evaluate(case, cache, output, Path('unused'), word, reject)
        require(not result['pipeline_pass'] and result['classification'] == 'word-confirmed-gap', 'A Word-accepted rejection became a passing compatibility expectation')
    def export_failure(executable, arguments):
        return {'returncode': 0 if len(arguments) == 2 else 3, 'diagnostic_codes': [], 'stdout': '', 'stderr': ''}
    require(evaluate(case, cache, output, Path('unused'), {'cases': {}}, export_failure)['gap'] == 'export', 'Import-only success concealed export failure')
    # Word text is an independent oracle; native self-roundtrip alone is insufficient.
    word['cases']['owned']['body_text_sha256'] = text_digest(['Word text'])
    def self_consistent(executable, arguments):
        if arguments[0] == 'inspect' and len(arguments) == 3:
            with ZipFile(arguments[-1], 'w') as package:
                package.writestr('word/document.xml', f'<document xmlns="{W[1:-1]}"><body><p><r><t>Other text</t></r></p></body></document>')
        return {'returncode': 0, 'diagnostic_codes': [], 'stdout': '', 'stderr': ''}
    require(evaluate(case, cache, output, Path('unused'), word, self_consistent)['gap'] == 'word-main-story-text', 'Self-roundtrip concealed a Word text mismatch')
    def no_output(executable, arguments):
        return {'returncode': 0, 'diagnostic_codes': [], 'stdout': '', 'stderr': ''}
    require(evaluate(case, cache, output, Path('unused'), word, no_output)['gap'] == 'export', 'Stale derived output supplied a passing export')
    bad = root / 'reference.json'
    word['cases']['owned']['input_sha256'] = '0' * 64
    bad.write_text(json.dumps(word), encoding='utf-8')
    try:
        references(bad, [case])
    except ValueError:
        pass
    else:
        raise AssertionError('A stale Word reference was accepted')
    try:
        evaluate(case, cache, cache / 'overwrite', Path('unused'), {'cases': {}}, export_failure)
    except ValueError:
        pass
    else:
        raise AssertionError('Derived output was allowed inside input cache')
print('PASS harness: rejected/unsupported/crashed/timed-out Word inputs stay gaps; export, stale reference and source cache guards hold')
