# SPDX-License-Identifier: LGPL-3.0-or-later
"""Synthetic memo profile: owned page frames, hierarchy, fields and OMML."""
from pathlib import Path
import sys
import zipfile
import xml.etree.ElementTree as ET
from headers import fixture as header_fixture, WP, A
from notes import packed, OFFICE, CTYPE
from packages import W, R, run

WPS = 'http://schemas.microsoft.com/office/word/2010/wordprocessingShape'
MC = 'http://schemas.openxmlformats.org/markup-compatibility/2006'
M = 'http://schemas.openxmlformats.org/officeDocument/2006/math'
CP = 'http://schemas.openxmlformats.org/officeDocument/2006/custom-properties'
VT = 'http://schemas.openxmlformats.org/officeDocument/2006/docPropsVTypes'


def frame(content, x=4200000, y=900000):
    """Modern choice and distinct fallback detect accidental double parsing."""
    return f'<q:r><mc:AlternateContent><mc:Choice Requires="wps"><q:drawing><d:anchor relativeHeight="12"><d:positionH relativeFrom="page"><d:posOffset>{x}</d:posOffset></d:positionH><d:positionV relativeFrom="page"><d:posOffset>{y}</d:posOffset></d:positionV><d:extent cx="1200000" cy="1500000"/><d:wrapNone/><g:graphic><g:graphicData uri="{WPS}"><wps:wsp><wps:spPr><g:prstGeom prst="rect"/><g:noFill/></wps:spPr><wps:txbx><q:txbxContent>{content}</q:txbxContent></wps:txbx><wps:bodyPr vert="horz" anchor="t" lIns="0" tIns="0" rIns="0" bIns="0"/></wps:wsp></g:graphicData></g:graphic></d:anchor></q:drawing></mc:Choice><mc:Fallback><q:r><q:t>UNSELECTED_FALLBACK</q:t></q:r></mc:Fallback></mc:AlternateContent></q:r>'


def fixture():
    parts = header_fixture()
    declarations = f'xmlns:q="{W}" xmlns:r="{OFFICE}" xmlns:d="{WP}" xmlns:g="{A}" xmlns:wps="{WPS}" xmlns:mc="{MC}"'
    fields = '<q:p><q:r><q:t xml:space="preserve">Page </q:t></q:r><q:fldSimple q:instr="PAGE"><q:r><q:t>9</q:t></q:r></q:fldSimple><q:r><q:t xml:space="preserve"> / </q:t></q:r><q:fldSimple q:instr="NUMPAGES"><q:r><q:t>99</q:t></q:r></q:fldSimple></q:p>'
    property_field = '<q:p><q:r><q:fldChar q:fldCharType="begin"/></q:r><q:r><q:instrText> DOCPROPERTY Status </q:instrText></q:r><q:r><q:fldChar q:fldCharType="separate"/></q:r><q:r><q:t>Approved</q:t></q:r><q:r><q:fldChar q:fldCharType="end"/></q:r></q:p>'
    date = '<q:p><q:sdt><q:sdtPr><q:date q:fullDate="2020-03-04T00:00:00Z"><q:dateFormat q:val="dd-MM-yyyy"/><q:lid q:val="nl-NL"/><q:storeMappedDataAs q:val="dateTime"/><q:calendar q:val="gregorian"/></q:date></q:sdtPr><q:sdtContent><q:r><q:t>04-03-2020</q:t></q:r></q:sdtContent></q:sdt></q:p>'
    parts['headers/default.xml'] = f'<q:hdr {declarations}><q:p>{frame(fields+property_field)}</q:p></q:hdr>'
    parts['headers/first.xml'] = f'<q:hdr {declarations}><q:p>{frame("<q:p><q:r><q:t>FIRST_PAGE</q:t></q:r></q:p>"+date)}</q:p></q:hdr>'
    parts['content/_rels/main.xml.rels'] = parts['content/_rels/main.xml.rels'].replace('</Relationships>', f'<Relationship Id="first" Type="{OFFICE}/header" Target="../headers/first.xml"/><Relationship Id="nums" Type="{OFFICE}/numbering" Target="../data/numbering.xml"/><Relationship Id="styles" Type="{OFFICE}/styles" Target="../data/styles.xml"/></Relationships>')
    parts['_rels/.rels'] = parts['_rels/.rels'].replace('</Relationships>', f'<Relationship Id="custom" Type="{OFFICE}/custom-properties" Target="metadata/custom.xml"/></Relationships>')
    parts['metadata/custom.xml'] = f'<Properties xmlns="{CP}" xmlns:vt="{VT}"><property fmtid="{{D5CDD505-2E9C-101B-9397-08002B2CF9AE}}" pid="2" name="Status"><vt:lpwstr>Approved</vt:lpwstr></property></Properties>'
    parts['[Content_Types].xml'] = parts['[Content_Types].xml'].replace('</Types>', f'<Override PartName="/headers/first.xml" ContentType="{CTYPE}header+xml"/></Types>')
    styles = []
    for level in range(2):
        styles.append(f'<q:style q:type="paragraph" q:styleId="H{level}"><q:name q:val="Heading {level}"/><q:pPr><q:numPr><q:ilvl q:val="{level}"/><q:numId q:val="8"/></q:numPr></q:pPr></q:style>')
    parts['data/styles.xml'] = f'<q:styles xmlns:q="{W}">{"".join(styles)}</q:styles>'
    levels = []
    for level in range(2):
        pattern = '%1.' if level == 0 else '%1.%2.'
        levels.append(f'<q:lvl q:ilvl="{level}"><q:start q:val="1"/><q:numFmt q:val="decimal"/><q:pStyle q:val="H{level}"/><q:lvlText q:val="{pattern}"/><q:pPr><q:tabs><q:tab q:val="num" q:pos="0"/></q:tabs><q:ind q:left="720" q:hanging="720"/></q:pPr><q:rPr><q:sz q:val="18"/></q:rPr></q:lvl>')
    parts['data/numbering.xml'] = f'<q:numbering xmlns:q="{W}"><q:abstractNum q:abstractNumId="2">{"".join(levels)}</q:abstractNum><q:num q:numId="8"><q:abstractNumId q:val="2"/></q:num></q:numbering>'
    body = ''.join(f'<q:p><q:pPr><q:pStyle q:val="H{level}"/></q:pPr><q:r><q:t>Heading</q:t></q:r></q:p>' for level in [0,1,1,0,1])
    formula = f'<q:p xmlns:m="{M}"><m:oMath><m:r><m:t>x=</m:t></m:r><m:rad><m:radPr><m:degHide m:val="1"/></m:radPr><m:deg/><m:e><m:r><m:t>3</m:t></m:r></m:e></m:rad><m:d><m:e><m:func><m:fName><m:r><m:rPr><m:sty m:val="p"/></m:rPr><m:t>cos</m:t></m:r></m:fName><m:e><m:r><m:t>x</m:t></m:r></m:e></m:func></m:e></m:d></m:oMath></q:p>'
    parts['content/main.xml'] = parts['content/main.xml'].replace('<q:sectPr>', body+formula+'<q:p><q:pPr><q:pageBreakBefore/></q:pPr><q:r><q:t>Second physical page</q:t></q:r></q:p><q:sectPr><q:headerReference q:type="first" r:id="first"/><q:titlePg/>')
    return parts


def verify(path):
    with zipfile.ZipFile(path) as z:
        main = ET.fromstring(z.read('word/document.xml'))
        assert len(main.findall(f'.//{{{M}}}rad')) == 1
        assert len(main.findall(f'.//{{{M}}}func')) == 1
        assert main.find(f'.//{{{W}}}titlePg') is not None
        assert len(main.findall(f'.//{{{W}}}headerReference')) == 2
        styles = ET.fromstring(z.read('word/styles.xml'))
        assert len(styles.findall(f'.//{{{W}}}numPr')) == 2
        numbers = ET.fromstring(z.read('word/numbering.xml'))
        assert {n.get(f'{{{W}}}ilvl') for n in numbers.findall(f'.//{{{W}}}lvl')} == {'0', '1'}
        for name in ['word/header.xml', 'word/firstHeader.xml']:
            header = ET.fromstring(z.read(name))
            assert len(header.findall(f'.//{{{WPS}}}txbx')) == 1
            assert 'UNSELECTED_FALLBACK' not in ''.join(header.itertext())
        first = ET.fromstring(z.read('word/firstHeader.xml'))
        assert first.find(f'.//{{{W}}}date').get(f'{{{W}}}fullDate') == '2020-03-04T00:00:00Z'
        custom = ET.fromstring(z.read('docProps/custom.xml'))
        assert ''.join(custom.itertext()) == 'Approved'


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder/'source.docx'; source.write_bytes(packed(fixture()))
    for cycle in range(2):
        output = folder/f'saved-{cycle}.docx'; run(executable, 'inspect', source, output); verify(output); source=output
    for name, old, new, code in [('rotated', '<g:prstGeom', '<g:xfrm rot="1"/><g:prstGeom', 'text-frame-shape'), ('direction', 'vert="horz"', 'vert="vert"', 'text-frame-direction')]:
        parts=fixture();parts['headers/default.xml']=parts['headers/default.xml'].replace(old,new)
        path=folder/f'{name}.docx';path.write_bytes(packed(parts));run(executable,'inspect',path,expected=3,code=code)
    cases = [
        ('missing-property', 'metadata/custom.xml', 'name="Status"', 'name="Other"', 3, 'missing-document-property'),
        ('typed-property', 'metadata/custom.xml', 'vt:lpwstr', 'vt:bool', 3, 'custom-property-type'),
        ('unknown-math', 'content/main.xml', 'm:rad', 'm:limLow', 3, 'math-structure'),
        ('field-without-separator', 'headers/default.xml', '<q:fldChar q:fldCharType="separate"/>', '', 1, None),
    ]
    for name, part, old, new, expected, code in cases:
        parts=fixture();assert old in parts[part];parts[part]=parts[part].replace(old,new)
        path=folder/f'{name}.docx';path.write_bytes(packed(parts));run(executable,'inspect',path,expected=expected,code=code)
    print('PASS synthetic page frames, fields, hierarchy, formula and two DOCX cycles')


if __name__ == '__main__':
    if sys.argv[1] == 'fixture':
        folder=Path(sys.argv[2]);folder.mkdir(parents=True,exist_ok=True);(folder/'source.docx').write_bytes(packed(fixture()))
    else:
        qualify(Path(sys.argv[1]),Path(sys.argv[2]))
