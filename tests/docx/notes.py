# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent note-part packages and strict ZIP/XML roundtrip qualification."""
from pathlib import Path
from io import BytesIO
import sys
import zipfile
import xml.etree.ElementTree as ET
from packages import W, R, T, run

OFFICE = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
CTYPE = 'application/vnd.openxmlformats-officedocument.wordprocessingml.'


def fixture():
    """Use unrelated part paths/IDs, same IDs across kinds, and part-local links."""
    def wrap(tag, body):
        return f'<q:{tag} xmlns:q="{W}" xmlns:r="{OFFICE}">{body}</q:{tag}>'
    def rule(kind, number, continuation=False):
        name = 'continuationSeparator' if continuation else 'separator'
        return f'<q:{kind} q:id="{number}" q:type="{name}"><q:p><q:pPr><q:spacing q:after="0" q:line="240" q:lineRule="auto"/></q:pPr><q:r><q:{name}/></q:r></q:p></q:{kind}>'
    marker = '<q:r><q:rPr><q:color q:val="663399"/><q:sz q:val="18"/><q:vertAlign q:val="superscript"/></q:rPr><q:footnoteRef/></q:r>'
    foot = rule('footnote', -1) + rule('footnote', 0, True)
    foot += f'<q:footnote q:id="7"><q:p>{marker}<q:r><q:t>First note.</q:t></q:r></q:p><q:p><q:bookmarkStart q:id="0" q:name="NoteMark"/><q:hyperlink r:id="noteLink"><q:r><q:t>Note link</q:t></q:r></q:hyperlink><q:bookmarkEnd q:id="0"/></q:p></q:footnote>'
    foot += '<q:footnote q:id="8"><q:p><q:r><q:footnoteRef/></q:r></q:p></q:footnote>'
    end = rule('endnote', -1) + rule('endnote', 0, True)
    end += '<q:endnote q:id="7"><q:p><q:r><q:rPr><q:i/></q:rPr><q:endnoteRef/></q:r><q:r><q:t>End note.</q:t></q:r></q:p></q:endnote>'
    body = '<q:p><q:bookmarkStart q:id="0" q:name="BodyMark"/><q:r><q:t>Body before</q:t><q:footnoteReference q:id="7"/><q:t> between </q:t><q:footnoteReference q:id="8"/><q:endnoteReference q:id="7"/></q:r><q:bookmarkEnd q:id="0"/></q:p>'
    types = f'<Types xmlns="{T}"><Override PartName="/content/main.xml" ContentType="{CTYPE}document.main+xml"/><Override PartName="/notes/f.xml" ContentType="{CTYPE}footnotes+xml"/><Override PartName="/notes/e.xml" ContentType="{CTYPE}endnotes+xml"/></Types>'
    return {
        '[Content_Types].xml': types,
        '_rels/.rels': f'<Relationships xmlns="{R}"><Relationship Id="main" Type="{OFFICE}/officeDocument" Target="content/main.xml"/></Relationships>',
        'content/main.xml': wrap('document', wrap('body', body)),
        'content/_rels/main.xml.rels': f'<Relationships xmlns="{R}"><Relationship Id="f" Type="{OFFICE}/footnotes" Target="../notes/f.xml"/><Relationship Id="e" Type="{OFFICE}/endnotes" Target="../notes/e.xml"/></Relationships>',
        'notes/f.xml': wrap('footnotes', foot),
        'notes/e.xml': wrap('endnotes', end),
        'notes/_rels/f.xml.rels': f'<Relationships xmlns="{R}"><Relationship Id="noteLink" Type="{OFFICE}/hyperlink" Target="mailto:synthetic@example.invalid" TargetMode="External"/></Relationships>',
    }


def packed(parts):
    result = BytesIO()
    with zipfile.ZipFile(result, 'w', zipfile.ZIP_DEFLATED) as z:
        for name, value in parts.items():
            z.writestr(name, value)
    return result.getvalue()


def verify(path):
    """Check real note elements, standard rules, marker ink and scoped links."""
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        main = ET.fromstring(z.read('word/document.xml'))
        assert len(main.findall(f'.//{{{W}}}footnoteReference')) == 2
        assert len(main.findall(f'.//{{{W}}}endnoteReference')) == 1
        assert '\ufffc' not in ''.join(main.itertext())
        values = []
        for role, kind, expected in [('footnotes', 'footnote', ['First note.Note link', '']), ('endnotes', 'endnote', ['End note.'])]:
            root = ET.fromstring(z.read(f'word/{role}.xml'))
            normal = [n for n in root if n.get(f'{{{W}}}type', 'normal') == 'normal']
            assert [''.join(n.itertext()) for n in normal] == expected
            assert len(root.findall(f'.//{{{W}}}separator')) == 1
            assert len(root.findall(f'.//{{{W}}}continuationSeparator')) == 1
            assert all(len(n.findall(f'.//{{{W}}}{kind}Ref')) == 1 for n in normal)
            values.append(expected)
        foot = ET.fromstring(z.read('word/footnotes.xml'))
        mark = foot.find(f'.//{{{W}}}footnoteRef/..')
        assert mark.find(f'{{{W}}}rPr/{{{W}}}color').get(f'{{{W}}}val') == '663399'
        assert mark.find(f'{{{W}}}rPr/{{{W}}}sz').get(f'{{{W}}}val') == '18'
        assert mark.find(f'{{{W}}}rPr/{{{W}}}vertAlign').get(f'{{{W}}}val') == 'superscript'
        links = ET.fromstring(z.read('word/_rels/footnotes.xml.rels'))
        assert links[0].get('Target') == 'mailto:synthetic@example.invalid'
        assert b'mailto:' not in z.read('word/_rels/document.xml.rels')
        types = ET.fromstring(z.read('[Content_Types].xml'))
        assert all(any(n.get('ContentType') == CTYPE + role + '+xml' for n in types) for role in ('footnotes', 'endnotes'))
        settings = ET.fromstring(z.read('word/settings.xml'))
        for kind in ('footnote', 'endnote'):
            group = settings.find(f'{{{W}}}{kind}Pr')
            assert group is not None, 'Used note kind must identify its separator templates'
            assert {n.get(f'{{{W}}}id') for n in group.findall(f'{{{W}}}{kind}')} == {'-1', '0'}
    return values


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder / 'source.docx'
    source.write_bytes(packed(fixture()))
    previous = source
    for cycle in range(2):
        output = folder / f'saved-{cycle}.docx'
        run(executable, 'inspect', previous, output)
        verify(output)
        previous = output
    false_custom = fixture()
    false_custom['content/main.xml'] = false_custom['content/main.xml'].replace('<q:footnoteReference q:id="7"', '<q:footnoteReference q:customMarkFollows="false" q:id="7"', 1)
    path = folder / 'explicit-automatic.docx'; path.write_bytes(packed(false_custom))
    run(executable, 'inspect', path)
    cases = [
        ('missing-body', 'notes/f.xml', 'q:id="7"', 'q:id="77"', 1, None),
        ('duplicate-id', 'notes/f.xml', 'q:id="8"', 'q:id="7"', 1, None),
        ('reused-reference', 'content/main.xml', 'q:id="8"', 'q:id="7"', 1, None),
        ('missing-marker', 'notes/f.xml', '<q:footnoteRef/>', '', 3, 'note-marker'),
        ('duplicate-marker', 'notes/f.xml', '<q:footnoteRef/>', '<q:footnoteRef/><q:footnoteRef/>', 1, None),
        ('wrong-marker-kind', 'notes/f.xml', '<q:footnoteRef/>', '<q:endnoteRef/>', 1, None),
        ('misplaced-marker', 'notes/f.xml', '<q:footnoteRef/>', '<q:t>before</q:t><q:footnoteRef/>', 1, None),
        ('custom-rule', 'notes/f.xml', '<q:separator/>', '<q:t>custom rule</q:t>', 3, 'note-separator'),
        ('wrong-content-type', '[Content_Types].xml', CTYPE+'footnotes+xml', CTYPE+'styles+xml', 1, None),
        ('external-part', 'content/_rels/main.xml.rels', 'Id="f"', 'Id="f" TargetMode="External"', 1, None),
        ('custom-mark', 'content/main.xml', '<q:footnoteReference q:id="7"', '<q:footnoteReference q:customMarkFollows="1" q:id="7"', 3, 'note-custom-mark'),
        ('orphan', 'content/main.xml', '<q:footnoteReference q:id="8"/>', '', 3, 'unreferenced-note'),
        ('wrong-reference-namespace', 'content/main.xml', '<q:footnoteReference q:id="7"/>', '<bad:footnoteReference xmlns:bad="urn:wrong" bad:id="7"/>', 3, 'inline-feature'),
        ('duplicate-expanded-id', 'content/main.xml', '<q:footnoteReference q:id="7"/>', f'<q:footnoteReference xmlns:alias="{W}" q:id="7" alias:id="8"/>', 1, None),
        ('duplicate-relationship', 'content/_rels/main.xml.rels', 'Id="e"', 'Id="f"', 1, None),
        ('bad-custom-boolean', 'content/main.xml', '<q:footnoteReference q:id="7"', '<q:footnoteReference q:customMarkFollows="unknown" q:id="7"', 1, None),
        ('missing-selector', 'content/main.xml', '</q:body>', '<q:sectPr><q:footnotePr><q:footnote q:id="999"/></q:footnotePr></q:sectPr></q:body>', 1, None),
    ]
    for name, part, old, new, expected, code in cases:
        parts = fixture()
        parts[part] = parts[part].replace(old, new, 1)
        path = folder / (name+'.docx')
        path.write_bytes(packed(parts))
        run(executable, 'inspect', path, expected=expected, code=code)
    parts = fixture(); del parts['notes/f.xml']
    path = folder / 'missing-part.docx'; path.write_bytes(packed(parts))
    run(executable, 'inspect', path, expected=1)
    print('PASS independent footnote/endnote OPC, markers/rules, scoped links, two cycles and malformed/loss controls')


if __name__ == '__main__':
    qualify(Path(sys.argv[1]), Path(sys.argv[2]))
