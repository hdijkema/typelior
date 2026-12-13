# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent structured-report package, unrelated to any private source file."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run
from notes import OFFICE, CTYPE, packed


def fixture():
    """Use relocated parts, continuous sections, controls and a spanning TOC."""
    def paragraph(text, properties=''):
        return f'<q:p><q:pPr>{properties}</q:pPr><q:r><q:t>{text}</q:t></q:r></q:p>'
    def section(header, top, start='continuous'):
        return f'<q:sectPr><q:headerReference q:type="default" r:id="{header}"/><q:type q:val="{start}"/><q:pgSz q:w="11905" q:h="16837"/><q:pgMar q:left="2500" q:right="1000" q:top="{top}" q:bottom="1000" q:header="400"/></q:sectPr>'
    control_ids=iter(range(-17,-30,-1))
    def control(kind, content, name):
        binding='<q:dataBinding q:xpath="/local/value" q:storeItemID="{LOCAL}"/>'
        return f'<q:sdt><q:sdtPr><q:alias q:val="{name}"/><q:tag q:val="local-tag"/><q:id q:val="{next(control_ids)}"/>{binding}{kind}</q:sdtPr><q:sdtContent>{content}</q:sdtContent></q:sdt>'
    body = paragraph('Cover boundary', section('cover', 3000))
    body += '<q:p>' + control('<q:text/>', '<q:r><q:t>Local title</q:t></q:r>', 'Title') + '</q:p>'
    body += '<q:p>' + control('<q:dropDownList><q:listItem q:displayText="Draft" q:value="draft"/><q:listItem q:displayText="Final" q:value="final"/></q:dropDownList>', '<q:r><q:t>Draft</q:t></q:r>', 'Status') + '</q:p>'
    cell = '<q:tc>' + paragraph('Wrapped cell') + '</q:tc>'
    body += '<q:tbl><q:tblPr><q:tblStyle q:val="Conditional"/><q:tblLook q:firstRow="1" q:firstColumn="1" q:noHBand="0" q:noVBand="1"/><q:tblLayout q:type="fixed"/></q:tblPr><q:tblGrid><q:gridCol q:w="2000"/><q:gridCol q:w="600"/></q:tblGrid><q:tr>'
    body += control('<q:text/>', cell, 'Cell category') + '<q:tc><q:tcPr><q:shd q:fill="FFDD00"/></q:tcPr>' + paragraph('Ordinary cell') + '</q:tc></q:tr>'
    date='<q:date q:fullDate="2026-02-28T00:00:00Z"><q:dateFormat q:val="d-M-yyyy"/><q:lid q:val="en-GB"/><q:calendar q:val="gregorian"/></q:date>'
    body += '<q:tr><q:tc>' + paragraph('Body left') + '</q:tc><q:tc><q:p>' + control(date, '<q:r><q:t>28-02-2026</q:t></q:r>', 'Date') + '</q:p></q:tc></q:tr></q:tbl>'
    body += '<q:p><q:r><q:br q:type="page"/></q:r></q:p>'
    body += paragraph('End first section', section('body', 1500))
    body += '<q:p><q:r><q:fldChar q:fldCharType="begin"/></q:r><q:r><q:instrText> TOC \\o "1-2" \\h </q:instrText></q:r><q:r><q:fldChar q:fldCharType="separate"/></q:r><q:r><q:t xml:space="preserve">Contents entry </q:t></q:r><q:fldSimple q:instr="PAGEREF target \\h"><q:r><q:t>999</q:t></q:r></q:fldSimple></q:p>'
    body += '<q:p><q:r><q:fldChar q:fldCharType="end"/></q:r></q:p>'
    body += '<q:p><q:r><q:br q:type="page"/></q:r></q:p>'
    body += '<q:p><q:bookmarkStart q:id="5" q:name="target"/><q:r><q:t>Destination heading</q:t></q:r></q:p><q:bookmarkEnd q:id="5"/>'
    body += section('body', 1500)
    types = f'<Types xmlns="{T}"><Override PartName="/body/report.xml" ContentType="{CTYPE}document.main+xml"/>'
    relations = f'<Relationships xmlns="{R}">'
    types += f'<Override PartName="/format/styles.xml" ContentType="{CTYPE}styles+xml"/>'
    relations += f'<Relationship Id="styles" Type="{OFFICE}/styles" Target="../format/styles.xml"/>'
    for role in ['cover', 'body']:
        types += f'<Override PartName="/head/{role}.xml" ContentType="{CTYPE}header+xml"/>'
        relations += f'<Relationship Id="{role}" Type="{OFFICE}/header" Target="../head/{role}.xml"/>'
    return {
        '[Content_Types].xml': types + '</Types>',
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="main" Type="{OFFICE}/officeDocument" Target="body/report.xml"/></Relationships>',
        'body/_rels/report.xml.rels': relations + '</Relationships>',
        'body/report.xml': f'<q:document xmlns:q="{W}" xmlns:r="{OFFICE}"><q:body>{body}</q:body></q:document>',
        'head/cover.xml': f'<q:hdr xmlns:q="{W}">{paragraph("Cover header")}</q:hdr>',
        'head/body.xml': f'<q:hdr xmlns:q="{W}">{paragraph("Body header")}</q:hdr>',
        'format/styles.xml': f'<q:styles xmlns:q="{W}"><q:style q:type="table" q:styleId="Conditional"><q:name q:val="Conditional fixture"/><q:tblStylePr q:type="firstRow"><q:rPr><q:b/><q:color q:val="FFFFFF"/></q:rPr><q:tcPr><q:shd q:fill="204060"/></q:tcPr></q:tblStylePr><q:tblStylePr q:type="band1Horz"><q:tcPr><q:shd q:fill="C0D0E0"/></q:tcPr></q:tblStylePr></q:style></q:styles>',
    }


def verify(path):
    """Check standard field structure, complete cells and local control metadata."""
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read('word/document.xml'))
        ns = {'w': W}
        controls = root.findall('.//w:sdt', ns)
        assert len(controls) == 4
        assert all(c.find('w:sdtPr/w:dataBinding', ns) is None for c in controls)
        assert sorted(c.find('w:sdtPr/w:alias', ns).get(f'{{{W}}}val') for c in controls) == ['Cell category', 'Date', 'Status', 'Title']
        assert len(root.findall('.//w:tc', ns)) == 4
        assert len(root.findall('.//w:listItem', ns)) == 2
        instructions = [''.join(n.itertext()) for n in root.findall('.//w:instrText', ns)]
        assert len(instructions) == 1 and instructions[0].strip().startswith('TOC ')
        assert len(root.findall('.//w:fldSimple', ns)) == 1
        assert root.find('.//w:fldSimple', ns).get(f'{{{W}}}instr').startswith('PAGEREF target')
        assert len(root.findall('.//w:sectPr', ns)) == 3
        assert len([n for n in archive.namelist() if n.startswith('word/header') and n.endswith('.xml')]) == 2
        for value in ['Local title', 'Wrapped cell', 'Ordinary cell', 'Destination heading']:
            assert value in ''.join(root.itertext())


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder/'source.docx'; source.write_bytes(packed(fixture()))
    for cycle in range(3):
        output = folder/f'saved-{cycle}.docx'; run(executable, 'inspect', source, output); verify(output); source = output
    for name, old, new in [
        ('missing-reference', 'PAGEREF target', 'PAGEREF absent'),
        ('relative-reference', 'PAGEREF target', 'PAGEREF target \\p'),
        ('unclosed-index', '<q:fldChar q:fldCharType="end"/>', ''),
        ('missing-cell', '<q:gridCol q:w="2000"/><q:gridCol q:w="600"/>', '<q:gridCol q:w="2000"/><q:gridCol q:w="600"/><q:gridCol q:w="2000"/>'),
    ]:
        parts=fixture();parts['body/report.xml']=parts['body/report.xml'].replace(old,new)
        path=folder/(name+'.docx');path.write_bytes(packed(parts));run(executable,'inspect',path,expected=3 if name in ('missing-cell','relative-reference') else 1)
    print('PASS sections, local controls, wrapped cell, spanning TOC and page-reference structure')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder=Path(sys.argv[2]);folder.mkdir(parents=True,exist_ok=True);(folder/'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]),Path(sys.argv[2]))
