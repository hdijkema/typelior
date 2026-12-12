# SPDX-License-Identifier: LGPL-3.0-or-later
"""Synthetic structured formulas, offline image links and paragraph policies."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from columns import fixture as column_fixture
from notes import OFFICE, packed
from packages import W, R, run
from review import M
from headers import WP, A

PIC = 'http://schemas.openxmlformats.org/drawingml/2006/picture'
TARGET = 'https://example.invalid/offline-picture.png?x=1&y=2'


def text(value):
    return f'<m:r><m:t>{value}</m:t></m:r>'


def fixture():
    """Use unrelated prefixes, real OMML nesting and a deliberately absent image."""
    parts = column_fixture()
    sup = f'<m:sSup><m:e>{text("x")}</m:e><m:sup>{text("4")}</m:sup></m:sSup>'
    sub = f'<m:sSub><m:e>{text("y")}</m:e><m:sub>{text("2")}</m:sub></m:sSub>'
    fraction = f'<m:f><m:num>{text("n!")}</m:num><m:den>{text("k!")}</m:den></m:f>'
    root = f'<m:rad><m:deg>{text("4")}</m:deg><m:e>{text("1")}</m:e></m:rad>'
    array = f'<m:eqArr><m:e>{sup}{text("=1")}</m:e><m:e/><m:e>{text("x=")}{root}</m:e></m:eqArr>'
    binomial = f'<m:d><m:e><m:eqArr><m:e>{text("n")}</m:e><m:e>{text("k")}</m:e></m:eqArr></m:e></m:d>'
    picture = f'<w:r><w:drawing><wp:anchor relativeHeight="3" distL="0" distR="127000"><wp:positionH relativeFrom="column"><wp:posOffset>95250</wp:posOffset></wp:positionH><wp:positionV relativeFrom="paragraph"><wp:posOffset>95250</wp:posOffset></wp:positionV><wp:extent cx="1905000" cy="1657350"/><wp:wrapSquare wrapText="largest"/><wp:docPr id="1" name="Offline" descr="Unavailable linked picture"/><a:graphic><a:graphicData uri="{PIC}"><p:pic><p:blipFill><a:blip r:link="picture"/><a:srcRect/><a:stretch><a:fillRect/></a:stretch></p:blipFill><p:spPr><a:prstGeom prst="rect"/></p:spPr></p:pic></a:graphicData></a:graphic></wp:anchor></w:drawing></w:r>'
    paragraphs = f'<w:p><w:r><w:t>Inline math: </w:t></w:r><m:oMath>{binomial}{text("=")}{fraction}{sup}{sub}</m:oMath></w:p><w:p><m:oMathPara><m:oMath>{array}</m:oMath></m:oMathPara></w:p>'
    paragraphs += '<w:p>'+picture+'<w:r><w:t>'+('Text wraps beside the offline image and continues across lines. '*12)+'</w:t></w:r></w:p>'
    paragraphs += '<w:p><w:r><w:t>'+('Following paragraph returns to full width below the picture. '*12)+'</w:t></w:r></w:p>'
    section = '<w:sectPr><w:pgSz w:w="11906" w:h="16838"/><w:pgMar w:left="1134" w:right="1134" w:top="1134" w:bottom="1134"/><w:formProt w:val="0"/></w:sectPr>'
    parts['word/document.xml'] = f'<w:document xmlns:w="{W}" xmlns:m="{M}" xmlns:r="{OFFICE}" xmlns:wp="{WP}" xmlns:a="{A}" xmlns:p="{PIC}"><w:body>{paragraphs}{section}</w:body></w:document>'
    parts['word/_rels/document.xml.rels'] = f'<Relationships xmlns="{R}"><Relationship Id="picture" Type="{OFFICE}/image" TargetMode="External" Target="{TARGET.replace("&", "&amp;")}"/><Relationship Id="styles" Type="{OFFICE}/styles" Target="styles.xml"/></Relationships>'
    parts['word/_rels/document.xml.rels'] = parts['word/_rels/document.xml.rels'].replace('</Relationships>', f'<Relationship Id="fonts" Type="{OFFICE}/fontTable" Target="fontTable.xml"/></Relationships>')
    parts['word/fontTable.xml'] = f'<w:fonts xmlns:w="{W}"><w:font w:name="Synthetic Missing Family"><w:altName w:val="Liberation Serif"/></w:font></w:fonts>'
    parts['word/styles.xml'] = f'<w:styles xmlns:w="{W}"><w:style w:type="paragraph" w:default="1" w:styleId="Normal"><w:name w:val="Normal"/><w:rPr><w:rFonts w:ascii="Synthetic Missing Family"/></w:rPr><w:pPr><w:suppressAutoHyphens/></w:pPr></w:style></w:styles>'
    return parts


def signature(node):
    """Compare semantic math independently of control/run formatting markup."""
    children = [signature(n) for n in node if not n.tag.endswith('Pr')]
    return node.tag, node.text if node.tag == f'{{{M}}}t' else '', children


def verify(path, expected):
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read('word/document.xml'))
        assert [signature(n) for n in root.findall(f'.//{{{M}}}oMath')] == expected
        assert root.find(f'.//{{{M}}}oMathPara') is not None
        image = root.find(f'.//{{{A}}}blip')
        relation = image.get(f'{{{OFFICE}}}link')
        edges = ET.fromstring(archive.read('word/_rels/document.xml.rels'))
        edge = next(n for n in edges if n.get('Id') == relation)
        assert edge.get('Target') == TARGET and edge.get('TargetMode') == 'External'
        assert root.find(f'.//{{{WP}}}wrapSquare').get('wrapText') == 'largest'
        assert not any('/media/' in n for n in archive.namelist())
        fonts = ET.fromstring(archive.read('word/fontTable.xml'))
        assert fonts.find(f'.//{{{W}}}altName').get(f'{{{W}}}val') == 'Liberation Serif'
        styles = ET.fromstring(archive.read('word/styles.xml'))
        assert styles.find(f'.//{{{W}}}suppressAutoHyphens') is not None


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    parts = fixture()
    expected = [signature(n) for n in ET.fromstring(parts['word/document.xml']).findall(f'.//{{{M}}}oMath')]
    source = folder/'source.docx'; source.write_bytes(packed(parts))
    for cycle in range(3):
        target = folder/f'saved-{cycle}.docx'; run(executable, 'inspect', source, target)
        verify(target, expected); source = target
    cases = [
        ('unknown', 'm:sSup', 'm:limLow', 3, 'math-structure'),
        ('missing-script', '<m:sup>'+text('4')+'</m:sup>', '', 1, None),
        ('duplicate-script', '<m:sup>'+text('4')+'</m:sup>', ('<m:sup>'+text('4')+'</m:sup>')*2, 1, None),
        ('protected', 'w:val="0"', 'w:val="1"', 3, 'form-protection'),
        ('cropped', '<a:srcRect/>', '<a:srcRect l="1"/>', 3, 'picture-transform'),
        ('wrap-side', 'wrapText="largest"', 'wrapText="bothSides"', 3, 'picture-wrap-side'),
    ]
    for name, old, new, expected_exit, code in cases:
        altered = fixture(); assert old in altered['word/document.xml']
        altered['word/document.xml'] = altered['word/document.xml'].replace(old, new)
        path = folder/f'{name}.docx'; path.write_bytes(packed(altered))
        run(executable, 'inspect', path, expected=expected_exit, code=code)
    for name, old, new in [('cyclic-font', 'Liberation Serif', 'Synthetic Missing Family'), ('duplicate-font', '</w:fonts>', '<w:font w:name="Synthetic Missing Family"><w:altName w:val="Liberation Sans"/></w:font></w:fonts>')]:
        altered = fixture(); altered['word/fontTable.xml'] = altered['word/fontTable.xml'].replace(old, new)
        path = folder/f'{name}.docx'; path.write_bytes(packed(altered)); run(executable, 'inspect', path, expected=1)
    print('PASS structured scientific math, offline image and three strict generations')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder = Path(sys.argv[2]); folder.mkdir(parents=True, exist_ok=True)
        (folder/'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]), Path(sys.argv[2]))
