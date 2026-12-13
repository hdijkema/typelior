# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent section/footer, hard-break and legacy-frame package fixture."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run
from notes import OFFICE, CTYPE, packed
from headers import WP, A, PIC, png


def fixture():
    """Use unrelated part names and a real, small decoded image resource."""
    vml = 'urn:schemas-microsoft-com:vml'
    namespaces = f'xmlns:q="{W}" xmlns:r="{OFFICE}" xmlns:v="{vml}" xmlns:z="urn:schemas-microsoft-com:office:word" xmlns:d="{WP}" xmlns:g="{A}" xmlns:p="{PIC}"'
    def section(footer, extra=''):
        return f'<q:sectPr><q:footerReference q:type="default" r:id="{footer}"/><q:pgSz q:w="7825" q:h="12531"/><q:pgMar q:left="1021" q:right="1134" q:top="1134" q:bottom="1134" q:footer="397"/>{extra}</q:sectPr>'
    def paragraph(text, properties=''):
        return f'<q:p><q:pPr>{properties}</q:pPr><q:r><q:t>{text}</q:t></q:r></q:p>'
    body = '<q:p><q:r><q:t>First</q:t><q:br q:type="page" q:clear="all"/><q:t>Second</q:t></q:r></q:p>'
    body += paragraph('First section end', section('one', '<q:footerReference q:type="first" r:id="empty"/><q:titlePg/>'))
    css = 'position:absolute;left:0;text-align:left;margin-left:20pt;margin-top:0pt;width:240pt;height:60pt;z-index:7;visibility:visible;mso-wrap-style:square;mso-wrap-distance-left:2pt;mso-wrap-distance-top:2pt;mso-wrap-distance-right:2pt;mso-wrap-distance-bottom:2pt;mso-position-horizontal-relative:text;mso-position-vertical-relative:text;v-text-anchor:top'
    body += f'<q:p><q:r><q:pict><v:rect style="{css}" strokeweight="0"><v:textbox inset="1mm,1mm,1mm,1mm"><q:txbxContent>{paragraph("Editable legacy frame")}</q:txbxContent></v:textbox><z:wrap type="square"/></v:rect></q:pict></q:r></q:p>'
    body += '<q:p/>' * 6 + paragraph('After the frame')
    picture = f'<q:r><q:drawing><d:anchor relativeHeight="9"><d:positionH relativeFrom="column"><d:posOffset>63500</d:posOffset></d:positionH><d:positionV relativeFrom="paragraph"><d:posOffset>63500</d:posOffset></d:positionV><d:extent cx="190500" cy="127000"/><d:wrapNone/><d:docPr id="1" name="Test"/><g:graphic><g:graphicData uri="{PIC}"><p:pic><p:blipFill><g:blip r:embed="image"/><g:stretch><g:fillRect/></g:stretch></p:blipFill><p:spPr><g:xfrm rot="1350000"/><g:prstGeom prst="rect"/><g:noFill/></p:spPr></p:pic></g:graphicData></g:graphic></d:anchor></q:drawing></q:r>'
    body += f'<q:p><q:pPr>{section("two")}</q:pPr>{picture}</q:p>'
    body += '<q:p><q:r><q:t>Final</q:t><q:br q:type="page"/><q:t>Final continuation</q:t></q:r></q:p>'
    body += section('two', '<q:pgNumType q:start="10"/>')
    def footer(prefix):
        content = f'<q:p><q:pPr><q:jc q:val="center"/></q:pPr><q:r><q:t xml:space="preserve">{prefix}</q:t></q:r><q:fldSimple q:instr="PAGE"><q:r><q:t>999</q:t></q:r></q:fldSimple></q:p>'
        return f'<q:ftr xmlns:q="{W}">{content}</q:ftr>'
    types = f'<Types xmlns="{T}"><Override PartName="/content/main.xml" ContentType="{CTYPE}document.main+xml"/><Default Extension="png" ContentType="image/png"/>'
    types += f'<Override PartName="/config/options.xml" ContentType="{CTYPE}settings+xml"/>'
    for name in ['one', 'two', 'empty']:
        types += f'<Override PartName="/tails/{name}.xml" ContentType="{CTYPE}footer+xml"/>'
    rels = f'<Relationships xmlns="{R}">'
    for name in ['one', 'two', 'empty']:
        rels += f'<Relationship Id="{name}" Type="{OFFICE}/footer" Target="../tails/{name}.xml"/>'
    rels += f'<Relationship Id="settings" Type="{OFFICE}/settings" Target="../config/options.xml"/>'
    rels += f'<Relationship Id="image" Type="{OFFICE}/image" Target="../pixels/test.png"/></Relationships>'
    return {
        '[Content_Types].xml': types + '</Types>',
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="document" Type="{OFFICE}/officeDocument" Target="content/main.xml"/></Relationships>',
        'content/_rels/main.xml.rels': rels,
        'content/main.xml': f'<q:document {namespaces}><q:body>{body}</q:body></q:document>',
        'tails/one.xml': footer('One '), 'tails/two.xml': footer('Two '),
        'tails/empty.xml': f'<q:ftr xmlns:q="{W}"><q:p/></q:ftr>',
        'config/options.xml': f'<q:settings xmlns:q="{W}"><q:mirrorMargins/></q:settings>',
        'pixels/test.png': png(),
    }


def verify(path):
    """Inspect exported standard XML with an independent parser, without IDs."""
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read('word/document.xml'))
        assert ET.fromstring(archive.read('word/settings.xml')).find(f'{{{W}}}mirrorMargins') is not None
        ns = {'w': W, 'd': WP, 'g': A}
        assert len(root.findall('.//w:sectPr', ns)) == 3
        for properties in root.findall('.//w:pPr', ns):
            if properties.find(f'{{{W}}}sectPr') is not None:
                assert properties[-1].tag == f'{{{W}}}sectPr'
        for section in root.findall('.//w:sectPr', ns):
            seen_format = False
            for child in section:
                if child.tag in [f'{{{W}}}headerReference', f'{{{W}}}footerReference']:
                    assert not seen_format
                else:
                    seen_format = True

        assert len(root.findall('.//w:br[@w:type="page"]', ns)) == 2
        assert 'Editable legacy frame' in ''.join(root.itertext())
        assert len(root.findall('.//w:txbxContent', ns)) == 1
        assert len(root.findall('.//d:anchor', ns)) == 2
        assert root.find('.//g:xfrm[@rot="1350000"]', ns) is not None
        assert root.find('.//w:pgNumType[@w:start="10"]', ns) is not None
        footers = [name for name in archive.namelist() if name.startswith('word/footer') and name.endswith('.xml')]
        assert len(footers) == 3
        assert sum(len(ET.fromstring(archive.read(name)).findall('.//w:fldSimple', ns)) for name in footers) == 2


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder/'source.docx'; source.write_bytes(packed(fixture()))
    for cycle in range(2):
        output = folder/f'saved-{cycle}.docx'; run(executable, 'inspect', source, output); verify(output); source = output
    broken = fixture(); broken['content/_rels/main.xml.rels'] = broken['content/_rels/main.xml.rels'].replace('../tails/one.xml', '../tails/absent.xml')
    path = folder/'missing-footer.docx'; path.write_bytes(packed(broken)); run(executable, 'inspect', path, expected=1)
    print('PASS sections, footer variants, hard breaks, rotated picture and editable legacy frame')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder = Path(sys.argv[2]); folder.mkdir(parents=True, exist_ok=True); (folder/'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]), Path(sys.argv[2]))
