# SPDX-License-Identifier: LGPL-3.0-or-later
"""Offline strict import/roundtrip targets; rejection is a gap, never an xfail."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from xml.etree import ElementTree as ET
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from qualify import manifest, checked_bytes

W = '{http://schemas.openxmlformats.org/wordprocessingml/2006/main}'


def text_digest(paragraphs):
    return hashlib.sha256(json.dumps(paragraphs, ensure_ascii=False,
                                    separators=(',', ':')).encode('utf-8')).hexdigest()


def body_text(path):
    """Match the recorded Word main-story scope, excluding text-box stories."""
    with ZipFile(path) as package:
        root = ET.fromstring(package.read('word/document.xml'))
    def inline(node):
        """Flatten text atoms without entering independent drawing stories."""
        if node.tag in (W + 'drawing', W + 'pict', W + 'txbxContent'):
            return ''
        if node.tag == W + 't':
            return node.text or ''
        if node.tag == W + 'tab':
            return '\t'
        if node.tag in (W + 'br', W + 'cr'):
            return '\f' if node.get(W + 'type') == 'page' else '\n'
        return ''.join(inline(child) for child in node)
    def paragraphs(node):
        if node.tag == W + 'p':
            yield inline(node)
        else:
            for child in node:
                yield from paragraphs(child)
    return list(paragraphs(root.find(W + 'body')))


def references(path, cases):
    """Bind observations to exact fixture bytes, never just a matching name."""
    value = json.loads(path.read_text(encoding='utf-8'))
    if value['version'] != 1:
        raise ValueError('Unknown Word observation version')
    known = {case['id']: case for case in cases}
    for identity, reference in value['cases'].items():
        if identity not in known or reference['input_sha256'] != known[identity]['sha256']:
            raise ValueError('Word observation belongs to different fixture bytes')
        if reference['status'] != 'accepted' or not reference['readonly_open']:
            raise ValueError('Unqualified Word observation')
    return value


def execute(executable, arguments):
    """Bound each headless native call and retain diagnostics outside the source."""
    try:
        result = subprocess.run([str(executable), *map(str, arguments)], capture_output=True,
                                encoding='utf-8', errors='replace', timeout=20)
        codes = sorted(set(re.findall(r'^UNSUPPORTED ([^\s]+)', result.stdout, re.M)))
        return {'returncode': result.returncode, 'diagnostic_codes': codes,
                'stdout': result.stdout[:48000], 'stderr': result.stderr[:48000]}
    except subprocess.TimeoutExpired:
        return {'returncode': 'timeout', 'diagnostic_codes': [], 'stdout': '', 'stderr': ''}


def evaluate(case, cache, output, executable, word, invoke=execute):
    """No lossy mode or expected-unsupported whitelist: every stage must succeed."""
    if not re.fullmatch(r'[A-Za-z0-9._-]+', case['id']):
        raise ValueError('Unsafe case id')
    checked_bytes(cache, case)
    original = (cache / case['filename']).resolve()
    folder = (output / case['id']).resolve()
    if not folder.is_relative_to(output.resolve()) or folder.is_relative_to(cache.resolve()):
        raise ValueError('Derived output must stay outside the source cache')
    folder.mkdir(parents=True, exist_ok=True)
    converted, second = folder / 'converted.docx', folder / 'second.docx'
    # Only these two derived files are owned here; stale output cannot supply a pass.
    for path in (converted, second):
        path.unlink(missing_ok=True)
    reference = word['cases'].get(case['id'])
    result = {'id': case['id'], 'input_sha256': case['sha256'],
              'word': 'accepted' if reference else 'unverified', 'stages': [],
              'pipeline_pass': False, 'full_word_compatibility': 'unqualified'}
    steps = [('import', ['inspect', original]),
             ('export', ['inspect', original, converted]),
             ('model-roundtrip', ['compare', original, converted]),
             ('reimport', ['inspect', converted, second]),
             ('second-model-roundtrip', ['compare', converted, second])]
    for stage, arguments in steps:
        observation = invoke(executable, arguments)
        if observation['returncode'] == 0 and stage in ('export', 'reimport') and not Path(arguments[-1]).is_file():
            observation['returncode'] = 'missing-output'
        result['stages'].append({'stage': stage, **observation})
        if observation['returncode'] != 0:
            result['gap'] = stage
            result['classification'] = 'word-confirmed-gap' if reference else 'import-gap-word-check-pending'
            break
    else:
        if reference and text_digest(body_text(converted)) != reference['body_text_sha256']:
            result['gap'] = 'word-main-story-text'
            result['classification'] = 'word-confirmed-gap'
        else:
            result['pipeline_pass'] = True
            result['classification'] = 'pipeline-pass-full-word-parity-pending'
            if reference:
                result['word_main_story_text'] = 'match'
    # A parser or exporter may never overwrite the admitted original.
    checked_bytes(cache, case)
    (folder / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    return result


def campaign(manifest_path, cache, output, executable, selected=None):
    """Run pinned strict targets offline and report unfinished work as failures."""
    value = manifest(manifest_path)
    if value['stage'] != 'word-compatibility-target' or value['case_count'] != len(value['cases']):
        raise ValueError('Expected complete Word-target inventory')
    if output.resolve().is_relative_to(cache.resolve()):
        raise ValueError('Output may not replace the input cache')
    output.mkdir(parents=True, exist_ok=True)
    output = output.resolve()
    checked_bytes(cache, value['notice'])
    word = references(manifest_path.with_name(value['word_reference_file']), value['cases'])
    cases = value['cases'] if selected is None else [case for case in value['cases'] if case['id'] == selected]
    if not cases:
        raise ValueError('Unknown case')
    results = []
    for case in cases:
        result = evaluate(case, cache, output, executable, word)
        results.append(result)
        print(('PASS import/model-roundtrip' if result['pipeline_pass'] else 'OPEN GAP') + ': ' +
              case['id'] + ' | ' + result['classification'], flush=True)
    summary = {'source_revision': value['source_revision'], 'cases': len(results),
               'pipeline_passes': sum(case['pipeline_pass'] for case in results),
               'open_gaps': sum(not case['pipeline_pass'] for case in results),
               'word_accepted': sum(case['word'] == 'accepted' for case in results),
               'full_word_compatibility_passes': 0,
               'gap_stages': dict(Counter(case['gap'] for case in results if not case['pipeline_pass'])),
               'results': results}
    # Per-case CTest runs have distinct report files, permitting parallel headless work.
    output.mkdir(parents=True, exist_ok=True)
    name = selected + '-summary.json' if selected else 'summary.json'
    (output / name).write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    print('Pipeline: {pipeline_passes}/{cases}; open gaps: {open_gaps}; '
          'Word-accepted inputs: {word_accepted}; full Word parity remains unqualified.'.format(**summary))
    return 0 if not summary['open_gaps'] else 1


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('manifest', type=Path)
    parser.add_argument('cache', type=Path)
    parser.add_argument('executable', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--case')
    args = parser.parse_args()
    sys.exit(campaign(args.manifest.resolve(), args.cache.resolve(), args.output.resolve(),
                      args.executable.resolve(strict=True), args.case))
