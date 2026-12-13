# SPDX-License-Identifier: LGPL-3.0-or-later
"""Explicit local DOCX/PDF preservation campaign; never publish supplied files."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET
import zipfile
from pypdf import PdfReader

W = '{http://schemas.openxmlformats.org/wordprocessingml/2006/main}'


def copy_input(source, destination):
    before = source.stat()
    data = source.read_bytes()
    after = source.stat()
    if before.st_size != after.st_size or before.st_mtime_ns != after.st_mtime_ns:
        raise RuntimeError('Input changed during capture; rerun after saving: ' + source.name)
    destination.write_bytes(data)
    return hashlib.sha256(data).hexdigest()


def run(command, log):
    result = subprocess.run(list(map(str, command)), capture_output=True, encoding='utf-8', errors='replace', timeout=60)
    log.write_text(result.stdout + result.stderr, encoding='utf-8')
    return result


def qualify(source, output, io, renderer, paired_only=False, native_input=None):
    """Capture explicit inputs; paired Word targets count import rejection as a gap."""
    if output.exists():
        raise FileExistsError('Choose a fresh output directory')
    output.mkdir(parents=True)
    report = {'scope': 'Local strict DOCX/semantic/recovery gate; PDF differences reported separately',
              'paired_only': paired_only, 'full_word_fidelity': 'unqualified', 'cases': []}
    errors = 0
    for index, original in enumerate(sorted(source.glob('*.docx'))):
        reference = original.with_suffix('.pdf')
        if paired_only and not reference.exists():
            continue
        case = output / ('case-' + str(index).zfill(3))
        case.mkdir()
        imported = case / 'input.docx'
        record = {'name': original.name, 'sha256': copy_input(original, imported)}
        with zipfile.ZipFile(imported) as archive:
            document = ET.fromstring(archive.read('word/document.xml'))
            record['features'] = {name: len(document.findall('.//' + W + name)) for name in ('p', 'tbl', 'sectPr', 'pict', 'drawing', 'instrText', 'ins', 'del')}
        if reference.exists():
            record['reference_pdf_sha256'] = copy_input(reference, case / 'reference.pdf')
            record['reference_pages'] = len(PdfReader(case / 'reference.pdf').pages)
        result = run([io, 'inspect', imported, case / 'saved.docx'], case / 'import.log')
        record['import_exit'] = result.returncode
        record['issues'] = sorted({line.split(' | ')[0] for line in result.stdout.splitlines() if line.startswith(('INFO ', 'UNSUPPORTED '))})
        if result.returncode == 3:
            record['status'] = 'import-gap' if paired_only else 'unsupported'
            if paired_only:
                errors += 1
        elif result.returncode:
            record['status'] = 'error'
            errors += 1
        else:
            record['status'] = 'preserved'
            commands = [
                ([io, 'compare', imported, case / 'saved.docx'], 'compare.log'),
                ([io, 'inspect', case / 'saved.docx', case / 'second.docx'], 'second.log'),
                ([io, 'compare', imported, case / 'second.docx'], 'compare-second.log'),
                ([renderer, imported, case / 'native'], 'render.log'),
                ([renderer, case / 'second.docx', case / 'native-second'], 'render-second.log'),
            ]
            if paired_only:
                commands.extend([
                    ([renderer, imported, case / 'native-edited', '--edit'], 'edit.log'),
                    ([io, 'inspect', case / 'native-edited/saved.docx', case / 'edited-second.docx'], 'edited-reopen.log'),
                    ([io, 'compare', case / 'native-edited/saved.docx', case / 'edited-second.docx'], 'edited-compare.log'),
                ])
            if native_input:
                commands.append(([native_input, imported, '--all-stories'], 'native-input.log'))
            for command, name in commands:
                outcome = run(command, case / name)
                if outcome.returncode:
                    record['status'] = 'error'
                    record['failure'] = name
                    errors += 1
                    break
            if record['status'] == 'preserved':
                native = json.loads((case / 'native/summary.json').read_text(encoding='utf-8'))
                second = json.loads((case / 'native-second/summary.json').read_text(encoding='utf-8'))
                record['native'] = native
                # Import information can disappear after normalizing theme RGB;
                # it is coverage metadata, not changed document geometry.
                geometry_same = (case / 'native/geometry.csv').read_bytes() == (case / 'native-second/geometry.csv').read_bytes()
                record['same_reopened_line_geometry'] = geometry_same
                if any(native[key] != second[key] for key in ('pages', 'paragraphs', 'tables', 'layout_issues')) or not geometry_same:
                    record['status'] = 'error'
                    record['failure'] = 'Reopening changed native layout totals'
                    errors += 1
                if 'reference_pages' in record:
                    record['same_page_count_as_word'] = native['pages'] == record['reference_pages']
        if hashlib.sha256(original.read_bytes()).hexdigest() != record['sha256']:
            raise RuntimeError('Original input changed during campaign: ' + original.name)
        if 'reference_pdf_sha256' in record and hashlib.sha256(reference.read_bytes()).hexdigest() != record['reference_pdf_sha256']:
            raise RuntimeError('Original reference PDF changed during campaign: ' + reference.name)
        report['cases'].append(record)
        print(original.name + ': ' + record['status'], flush=True)
    if not report['cases']:
        raise RuntimeError('No adjacent DOCX/PDF pairs found' if paired_only else 'No DOCX inputs found')
    report['errors'] = errors
    (output / 'report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('Strictly preserved:', sum(c['status'] == 'preserved' for c in report['cases']),
          'import gaps:', sum(c['status'] == 'import-gap' for c in report['cases']),
          'unsupported outside paired mode:', sum(c['status'] == 'unsupported' for c in report['cases']), 'failed cases:', errors)
    print('PDF page-count/visual differences remain separate; this is not a full Word fidelity score.')
    return bool(errors)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--inputs', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--io', type=Path, required=True)
    parser.add_argument('--renderer', type=Path, required=True)
    parser.add_argument('--paired-only', action='store_true', help='Only DOCX with adjacent PDF; unsupported imports are failing compatibility targets')
    parser.add_argument('--native', type=Path, help='Optional built serial native two-view editing probe')
    args = parser.parse_args()
    raise SystemExit(qualify(args.inputs.resolve(strict=True), args.output.resolve(), args.io.resolve(strict=True),
                           args.renderer.resolve(strict=True), args.paired_only, args.native.resolve(strict=True) if args.native else None))
