# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent solid-paragraph and repeated binary-picture packages."""
from pathlib import Path
import struct
import sys
import subprocess
import zlib
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run
from notes import OFFICE, CTYPE, packed
from headers import WP, A
PIC = 'http://schemas.openxmlformats.org/drawingml/2006/picture'


def png():
    def chunk(name, value):
        return struct.pack('>I', len(value)) + name + value + struct.pack('>I', zlib.crc32(name + value))
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 2, 2, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress((b'\0' + b'\x20\x80\xc0\xff' * 2) * 2)) + chunk(b'IEND', b'')


def picture():
    return f'<w:r><w:drawing><wp:inline><wp:extent cx="304800" cy="304800"/><a:graphic><a:graphicData uri="{PIC}"><pic:pic><pic:blipFill><a:blip r:embed="image"/></pic:blipFill><pic:spPr><a:xfrm/><a:prstGeom prst="rect"/></pic:spPr></pic:pic></a:graphicData></a:graphic></wp:inline></w:drawing></w:r>'


def fixture():
    paragraphs = []
    for n in range(300):
        properties = '<w:pPr><w:pStyle w:val="Body"/><w:spacing w:before="0" w:beforeAutospacing="0" w:after="80" w:afterAutospacing="0"/><w:shd w:val="clear" w:fill="EBF1DE"/></w:pPr>'
        paragraphs.append(f'<w:p>{properties}<w:r><w:t>Independent editable paragraph {n % 17}. Repeated source remains canonical and uses ordinary line breaking.</w:t></w:r>{picture() if n % 50 == 0 else ""}</w:p>')
    rows = ''.join('<w:tr>' + ''.join(f'<w:tc><w:p><w:r><w:t>Cell {r},{c}</w:t></w:r></w:p></w:tc>' for c in range(2)) + '</w:tr>' for r in range(12))
    table = '<w:tbl><w:tblPr><w:tblW w:type="dxa" w:w="8000"/></w:tblPr><w:tblGrid><w:gridCol w:w="4000"/><w:gridCol w:w="4000"/></w:tblGrid>' + rows + '</w:tbl>'
    ns = f'xmlns:w="{W}" xmlns:r="{OFFICE}" xmlns:wp="{WP}" xmlns:a="{A}" xmlns:pic="{PIC}"'
    styles = f'<w:styles xmlns:w="{W}"><w:style w:type="paragraph" w:styleId="Body"><w:name w:val="Synthetic body"/><w:pPr><w:spacing w:before="100" w:after="100" w:beforeAutospacing="1" w:afterAutospacing="1"/></w:pPr><w:rPr><w:rFonts w:ascii="Liberation Serif" w:hAnsi="Liberation Serif"/><w:sz w:val="22"/></w:rPr></w:style></w:styles>'
    return {
        '[Content_Types].xml': f'<Types xmlns="{T}"><Default Extension="binary" ContentType="application/octet-stream"/><Override PartName="/word/document.xml" ContentType="{CTYPE}document.main+xml"/><Override PartName="/word/styles.xml" ContentType="{CTYPE}styles+xml"/></Types>',
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="main" Type="{OFFICE}/officeDocument" Target="word/document.xml"/></Relationships>',
        'word/document.xml': f'<w:document {ns}><w:body>{"".join(paragraphs)}{table}<w:p/><w:sectPr><w:pgSz w:w="11906" w:h="16838"/><w:pgMar w:left="1440" w:right="1440" w:top="1440" w:bottom="1440"/></w:sectPr></w:body></w:document>',
        'word/_rels/document.xml.rels': f'<Relationships xmlns="{R}"><Relationship Id="style" Type="{OFFICE}/styles" Target="styles.xml"/><Relationship Id="image" Type="{OFFICE}/image" Target="media/picture.binary"/></Relationships>',
        'word/styles.xml': styles,
        'word/media/picture.binary': png(),
    }


def verify(path):
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read('word/document.xml'))
        assert len(root.findall('.//{' + WP + '}inline')) == 6
        assert len([name for name in archive.namelist() if '/media/' in name]) == 1
        for paragraph in root.findall('{' + W + '}body/{' + W + '}p')[:300]:
            properties = paragraph.find('{' + W + '}pPr')
            spacing = properties.find('{' + W + '}spacing')
            assert spacing.get('{' + W + '}beforeAutospacing') == '0'
            assert spacing.get('{' + W + '}afterAutospacing') == '0'
            assert properties.find('{' + W + '}shd').get('{' + W + '}fill') == 'EBF1DE'
        styles = ET.fromstring(archive.read('word/styles.xml'))
        assert any(n.get('{' + W + '}beforeAutospacing') == '1' for n in styles.iter('{' + W + '}spacing'))


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder / 'source.docx'
    source.write_bytes(packed(fixture()))
    for cycle in range(3):
        output = folder / f'saved-{cycle}.docx'
        run(executable, 'inspect', source, output)
        verify(output)
        source = output
    cases = [('pattern', 'w:val="clear"', 'w:val="diagCross"', 3, 'paragraph-shading'),
             ('boolean', 'w:beforeAutospacing="0"', 'w:beforeAutospacing="2"', 1, 'Invalid automatic paragraph spacing flag')]
    for name, old, new, expected, code in cases:
        parts = fixture()
        parts['word/document.xml'] = parts['word/document.xml'].replace(old, new, 1)
        path = folder / f'{name}.docx'
        path.write_bytes(packed(parts))
        if expected == 1:
            rejected = subprocess.run([str(executable), 'inspect', str(path)], capture_output=True, text=True, timeout=20)
            assert rejected.returncode == expected and code in rejected.stderr
        else:
            run(executable, 'inspect', path, expected=expected, code=code)
    parts = fixture()
    parts['word/media/picture.binary'] = b'An arbitrary binary payload is not an image.'
    path = folder / 'invalid-image.docx'
    path.write_bytes(packed(parts))
    rejected = subprocess.run([str(executable), 'inspect', str(path)], capture_output=True, text=True, timeout=20)
    assert rejected.returncode == 1 and 'Embedded image is neither PNG nor JPEG' in rejected.stderr
    # Canonical exports spell out formatting and can cross the former million-
    # node cap. Comments exercise the parser boundary without costly layout.
    for count, accepted in [(1000010, True), (2000010, False)]:
        parts = fixture()
        parts['word/document.xml'] = f'<w:document xmlns:w="{W}"><w:body>' + '<!--x-->' * count + '<w:p/></w:body></w:document>'
        path = folder / f'node-budget-{count}.docx'
        path.write_bytes(packed(parts))
        result = subprocess.run([str(executable), 'inspect', str(path)], capture_output=True, text=True, timeout=30)
        assert result.returncode == (0 if accepted else 1), result.stderr
        if not accepted:
            assert 'DOCX XML depth/nodes/DTD outside profile' in result.stderr
    print('PASS solid paragraph bands, explicit auto-spacing cancellation, shared binary images and three strict generations')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder = Path(sys.argv[2])
        folder.mkdir(parents=True, exist_ok=True)
        (folder / 'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]), Path(sys.argv[2]))
