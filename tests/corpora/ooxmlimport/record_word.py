# SPDX-License-Identifier: LGPL-3.0-or-later
"""Reduce an owned Word capture to pinned metadata and logical-text digests."""
import argparse
import hashlib
import json
from pathlib import Path
import re
from campaign import body_text, manifest, text_digest


def record(inventory, capture, mapping):
    """Never launch Word or retain captured prose; refuse stale/mismatched receipts."""
    source = manifest(inventory)
    admitted = {case['upstream_filename']: case for case in source['cases']}
    aliases = json.loads(mapping.read_text(encoding='utf-8'))
    receipt = json.loads((capture / 'manifest.json').read_text(encoding='utf-8'))
    if not receipt.get('complete') or receipt['pdf_skipped'] or receipt['docx_save_skipped']:
        raise ValueError('Require a complete owned DOCX/PDF capture')
    result = {'version': 1, 'captured_utc': receipt['captured_utc'],
              'word_version': receipt['word_version'], 'word_build': receipt['word_build'],
              'scope': 'Owned read-only inputs; macros disabled; logical main-story text in Word-saved OOXML, saved DOCX and PDF. No full semantic, layout or macro parity claim.',
              'text_normalization': 'Logical main-story paragraphs from Word-resaved XML, including nested tables; ignore text-box stories; w:tab/TAB, w:br/LF (page breaks/FF). UTF-8 compact JSON array. COM virtual end-of-row paragraphs are not source paragraphs.',
              'cases': {}}
    for observed in receipt['cases']:
        alias = observed['id']
        if not re.fullmatch('[a-z-]+', alias):
            raise ValueError('Unsafe capture alias')
        case = admitted[aliases[alias]]
        if observed['input_sha256'] != case['sha256']:
            raise ValueError('Capture does not belong to pinned fixture bytes')
        saved = capture / (alias + '-word.docx')
        pdf = capture / (alias + '.pdf')
        if hashlib.sha256(saved.read_bytes()).hexdigest() != observed['resaved_sha256'] or hashlib.sha256(pdf.read_bytes()).hexdigest() != observed['pdf_sha256']:
            raise ValueError('Captured output bytes changed')
        text = body_text(saved)
        if case['id'] in result['cases']:
            raise ValueError('Duplicate Word observation')
        result['cases'][case['id']] = {
            'input_sha256': case['sha256'], 'status': 'accepted', 'readonly_open': True,
            'saved_docx_sha256': observed['resaved_sha256'], 'pdf_sha256': observed['pdf_sha256'],
            'pages': observed['pages'], 'paragraph_count': len(text),
            'body_text_sha256': text_digest(text), 'full_semantics_verified': False,
            'layout_verified': False, 'com_paragraph_enumeration_count': len(observed['paragraphs']),
            'text_source': 'Word-resaved main-story XML'}
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('manifest', type=Path)
    parser.add_argument('capture', type=Path)
    parser.add_argument('mapping', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    output = args.output.resolve()
    if output in (args.manifest.resolve(), args.mapping.resolve()) or output.is_relative_to(args.capture.resolve()):
        raise ValueError('Observation output cannot replace source/capture evidence')
    value = record(args.manifest, args.capture, args.mapping)
    args.output.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8')
    print('Recorded Word metadata:', len(value['cases']))
