# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent margin-relative sidebar, theme, note and footer packages."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run
from notes import OFFICE, CTYPE, packed
from headers import WP, A
from review import WPS, MC


def frame(identity):
    body = '<w:p><w:r><w:rPr><w:b/></w:rPr><w:t>Editable sidebar.</w:t></w:r></w:p><w:p><w:r><w:t>Independent owned text remains editable and is never duplicated from the fallback.</w:t></w:r></w:p>'
    shape = f'<w:r><mc:AlternateContent><mc:Choice Requires="wps"><w:drawing><wp:anchor relativeHeight="{identity}" distL="114300" distR="114300" distT="91440" distB="91440"><wp:positionH relativeFrom="margin"><wp:posOffset>3175000</wp:posOffset></wp:positionH><wp:positionV relativeFrom="margin"><wp:posOffset>34925</wp:posOffset></wp:positionV><wp:extent cx="2032000" cy="2222500"/><wp:wrapSquare wrapText="bothSides"/><a:graphic><a:graphicData uri="{WPS}"><wps:wsp><wps:spPr><a:xfrm flipH="1"/><a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:solidFill><a:schemeClr val="accent3"><a:lumMod val="20000"/><a:lumOff val="80000"/></a:schemeClr></a:solidFill><a:ln w="12700"><a:solidFill><a:schemeClr val="tx1"/></a:solidFill></a:ln><a:effectLst/><a:extLst><a:ext uri="synthetic-hidden-effects"><a14:hiddenEffects><a:effectLst><a:outerShdw/></a:effectLst></a14:hiddenEffects></a:ext></a:extLst></wps:spPr><wps:txbx><w:txbxContent>{body}</w:txbxContent></wps:txbx><wps:bodyPr vert="horz" anchor="t" wrap="square" upright="1" lIns="91440" rIns="91440" tIns="91440" bIns="91440"><a:noAutofit/></wps:bodyPr></wps:wsp></a:graphicData></a:graphic></wp:anchor></w:drawing></mc:Choice><mc:Fallback><w:r><w:t>DO_NOT_READ_FALLBACK</w:t></w:r></mc:Fallback></mc:AlternateContent></w:r>'
    return shape


def fixture():
    text = 'Ordinary body text precedes the anchor but wraps beside its page margin sidebar. '*16
    lead = '<w:p><w:r><w:t>First page with two notes.</w:t><w:footnoteReference w:id="1"/><w:footnoteReference w:id="2"/><w:br w:type="page"/></w:r></w:p>'
    body = lead
    for identity in [1, 2]:
        body += f'<w:p><w:r><w:t>{text}</w:t></w:r></w:p><w:p>{frame(identity)}<w:r><w:t>Anchor paragraph after the wrapped body.</w:t></w:r></w:p>'
        if identity == 1:
            body += '<w:p><w:r><w:br w:type="page"/></w:r></w:p>'
    section = '<w:sectPr><w:footerReference w:type="default" r:id="footer"/><w:pgSz w:w="10000" w:h="14000"/><w:pgMar w:left="700" w:right="700" w:top="700" w:bottom="700" w:footer="250"/></w:sectPr>'
    namespaces = f'xmlns:w="{W}" xmlns:r="{OFFICE}" xmlns:wp="{WP}" xmlns:a="{A}" xmlns:wps="{WPS}" xmlns:mc="{MC}" xmlns:a14="http://schemas.microsoft.com/office/drawing/2010/main"'
    theme = f'<a:theme xmlns:a="{A}"><a:themeElements><a:clrScheme name="Synthetic"><a:dk1><a:sysClr val="windowText" lastClr="000000"/></a:dk1><a:accent3><a:srgbClr val="9BBB59"/></a:accent3></a:clrScheme></a:themeElements></a:theme>'
    note = ''.join(f'<w:footnote w:id="{n}"><w:p><w:r><w:footnoteRef/><w:t>Owned note {n}.</w:t></w:r></w:p></w:footnote>' for n in [1, 2])
    return {
        '[Content_Types].xml': f'<Types xmlns="{T}"><Override PartName="/word/document.xml" ContentType="{CTYPE}document.main+xml"/><Override PartName="/word/footnotes.xml" ContentType="{CTYPE}footnotes+xml"/><Override PartName="/word/footer.xml" ContentType="{CTYPE}footer+xml"/></Types>',
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="main" Type="{OFFICE}/officeDocument" Target="word/document.xml"/></Relationships>',
        'word/document.xml': f'<w:document {namespaces}><w:body>{body}{section}</w:body></w:document>',
        'word/_rels/document.xml.rels': f'<Relationships xmlns="{R}"><Relationship Id="theme" Type="{OFFICE}/theme" Target="../data/theme.xml"/><Relationship Id="notes" Type="{OFFICE}/footnotes" Target="footnotes.xml"/><Relationship Id="footer" Type="{OFFICE}/footer" Target="footer.xml"/><Relationship Id="settings" Type="{OFFICE}/settings" Target="settings.xml"/></Relationships>',
        'data/theme.xml': theme,
        'word/settings.xml': f'<w:settings xmlns:w="{W}"><w:autoHyphenation/></w:settings>',
        'word/footnotes.xml': f'<w:footnotes xmlns:w="{W}">{note}</w:footnotes>',
        'word/footer.xml': f'<w:ftr xmlns:w="{W}"><w:p><w:pPr><w:jc w:val="center"/></w:pPr><w:fldSimple w:instr="PAGE"><w:r><w:t>1</w:t></w:r></w:fldSimple></w:p></w:ftr>',
    }


def verify(path):
    with zipfile.ZipFile(path) as archive:
        main = ET.fromstring(archive.read('word/document.xml'))
        assert 'DO_NOT_READ_FALLBACK' not in ''.join(main.itertext())
        anchors = main.findall(f'.//{{{WP}}}anchor'); assert len(anchors) == 2
        for anchor in anchors:
            assert anchor.find(f'{{{WP}}}positionH').get('relativeFrom') == 'margin'
            assert anchor.find(f'{{{WP}}}positionV').get('relativeFrom') == 'margin'
            assert anchor.find(f'.//{{{A}}}xfrm').get('flipH') == '1'
            shape = anchor.find(f'.//{{{WPS}}}spPr')
            assert shape.find(f'{{{A}}}solidFill/{{{A}}}srgbClr').get('val') == 'EBF1DE'
            assert shape.find(f'{{{A}}}ln/{{{A}}}solidFill/{{{A}}}srgbClr').get('val') == '000000'
            assert anchor.find(f'.//{{{WPS}}}bodyPr/{{{A}}}noAutofit') is not None
        settings = ET.fromstring(archive.read('word/settings.xml'))
        assert settings.find(f'{{{W}}}autoHyphenation') is not None
        assert len(main.findall(f'.//{{{W}}}footnoteReference')) == 2


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder/'source.docx'; source.write_bytes(packed(fixture()))
    for cycle in range(3):
        output = folder/f'saved-{cycle}.docx'; run(executable, 'inspect', source, output)
        verify(output); source = output
    cases = [
        ('mixed-origin', 'relativeFrom="margin"', 'relativeFrom="page"', 3, 'text-frame-placement'),
        ('visible-effect', '<a:effectLst/>', '<a:effectLst><a:outerShdw/></a:effectLst>', 3, 'text-frame-shape'),
        ('autofit', '<a:noAutofit/>', '<a:spAutoFit/>', 3, 'text-frame-flow'),
        ('rotation', '<a:xfrm flipH="1"/>', '<a:xfrm rot="1"/>', 3, 'text-frame-shape'),
        ('theme-missing', 'val="accent3"', 'val="accent9"', 3, 'drawing-theme-color'),
        ('alpha', '<a:lumMod val="20000"/>', '<a:alpha val="50000"/>', 3, 'drawing-color-transform'),
        ('tint', '<a:lumMod val="20000"/>', '<a:tint val="50000"/>', 3, 'drawing-color-transform'),
        ('empty-color', '<a:schemeClr val="accent3"><a:lumMod val="20000"/><a:lumOff val="80000"/></a:schemeClr>', '<a:srgbClr val=""/>', 3, 'drawing-color'),
    ]
    for name, old, new, expected, code in cases:
        parts=fixture();parts['word/document.xml']=parts['word/document.xml'].replace(old,new,1)
        path=folder/f'{name}.docx';path.write_bytes(packed(parts));run(executable,'inspect',path,expected=expected,code=code)
    print('PASS margin frames, theme RGB, reflected rectangles, fixed extents, notes and three strict generations')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder=Path(sys.argv[2]);folder.mkdir(parents=True,exist_ok=True)
        (folder/'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]),Path(sys.argv[2]))
