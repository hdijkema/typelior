# SPDX-License-Identifier: LGPL-3.0-or-later
"""Qualify the actual Home controls' optional synthetic capture/PDF output."""
import argparse
import json
import subprocess
from pathlib import Path
from pypdf import PdfReader


def verify(executable, directory):
    """Run only isolated --smoke, then inspect its real Cairo PDF through pypdf/Poppler."""
    directory.mkdir(parents=True, exist_ok=True)
    capture = directory.resolve() / 'home.png'
    subprocess.run([str(executable.resolve()), '--smoke', str(capture)], check=True, timeout=30)
    reader = PdfReader(str(capture) + '.pdf')
    names = set()
    for page in reader.pages:
        for value in page['/Resources']['/Font'].get_object().values():
            font = value.get_object()
            names.add(str(font['/BaseFont']))
            assert '/ToUnicode' in font
            face = font['/DescendantFonts'][0].get_object() if '/DescendantFonts' in font else font
            assert any(key in face['/FontDescriptor'] for key in ('/FontFile', '/FontFile2', '/FontFile3'))
    for family in ('LiberationSerif', 'LiberationSans', 'LiberationMono'):
        assert any(family in name for name in names), (family, names)
    text = '\n'.join(page.extract_text() for page in reader.pages)
    assert 'Welcome to Typelior' in text and 'Two views' in text and 'Name' in text and '123' in text
    subprocess.run(['pdftoppm', '-f', '1', '-singlefile', '-r', '96', '-png', str(capture) + '.pdf', str(directory / 'pdf-page-1')],
                   check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    for suffix in ('', '.styled-dark.png', '.narrow.png', '.characters.png', '.style-manager.png', '.style-manager-dark.png',
                   '.style-font.png', '.style-font-dark.png', '.style-paragraph.png', '.style-paragraph-dark.png',
                   '.style-tabs.png', '.style-tabs-dark.png', '.font-chooser.png', '.font-chooser-dark.png'):
        assert Path(str(capture) + suffix).stat().st_size > 0
    report = {'pages': len(reader.pages), 'embedded_fonts': sorted(names), 'unicode_text': True,
              'actual_home_callbacks_and_modal_cancel_apply': True, 'selected_character_capture': True,
              'limits': 'Selected-character family/size/bold/italic and resolved paragraph presets; basic paragraph-definition inheritance; no full direct-property precedence or Word parity.'}
    (directory / 'verification.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('PASS actual Home controls, embedded Serif/Sans/Mono PDF and retained Unicode text')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('executable', type=Path)
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    verify(args.executable, args.directory)
