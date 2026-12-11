# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent equal-column DOCX admission and standard package checks."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run
from notes import OFFICE, CTYPE, packed


def fixture(continuous=False):
    paragraphs = ''.join(f'<w:p><w:r><w:t>Independent line {i:02}</w:t></w:r></w:p>' for i in range(32))
    section = '<w:sectPr><w:pgSz w:w="10000" w:h="14000"/><w:pgMar w:left="700" w:right="700" w:top="700" w:bottom="6500"/><w:cols w:num="2" w:space="500" w:sep="1"/></w:sectPr>'
    if continuous:
        section=section.replace('<w:sectPr>','<w:sectPr><w:type w:val="continuous"/>')
    return {
        '[Content_Types].xml': f'<Types xmlns="{T}"><Override PartName="/word/document.xml" ContentType="{CTYPE}document.main+xml"/></Types>',
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="main" Type="{OFFICE}/officeDocument" Target="word/document.xml"/></Relationships>',
        'word/document.xml': f'<w:document xmlns:w="{W}"><w:body>{paragraphs}{section}</w:body></w:document>',
    }


def qualify(executable, folder):
    """Retain column metadata through three standard saves; reject unsafe inputs."""
    folder.mkdir(parents=True, exist_ok=True)
    source = folder/'source.docx';source.write_bytes(packed(fixture()))
    for cycle in range(3):
        output = folder/f'saved-{cycle}.docx';run(executable, 'inspect', source, output)
        with zipfile.ZipFile(output) as archive:
            root = ET.fromstring(archive.read('word/document.xml'))
            columns = root.find(f'.//{{{W}}}cols')
            assert columns is not None
            assert [columns.get(f'{{{W}}}{key}') for key in ('num', 'space', 'sep')] == ['2', '500', '1']
            assert len(root.findall(f'.//{{{W}}}p')) == 32
        source = output
    source=folder/'continuous.docx';source.write_bytes(packed(fixture(True)))
    for cycle in range(3):
        output=folder/f'continuous-saved-{cycle}.docx';run(executable,'inspect',source,output)
        with zipfile.ZipFile(output) as archive:
            root=ET.fromstring(archive.read('word/document.xml'))
            assert root.find(f'.//{{{W}}}sectPr/{{{W}}}type').get(f'{{{W}}}val')=='continuous'
        source=output
    for name, old, new, code in (
        ('zero', 'w:num="2"', 'w:num="0"', 1),
        ('gap', 'w:space="500"', 'w:space="9000"', 1),
        ('unequal', 'w:num="2"', 'w:num="2" w:equalWidth="0"', 3),
    ):
        parts=fixture();parts['word/document.xml']=parts['word/document.xml'].replace(old,new)
        path=folder/(name+'.docx');path.write_bytes(packed(parts));run(executable,'inspect',path,expected=code)
    print('PASS equal columns, separator, three saves and invalid/unequal admission')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder=Path(sys.argv[2]);folder.mkdir(parents=True,exist_ok=True);(folder/'source.docx').write_bytes(packed(fixture()));(folder/'balanced.docx').write_bytes(packed(fixture(True)))
    else:
        qualify(Path(sys.argv[1]),Path(sys.argv[2]))
