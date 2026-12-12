# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent OPC/DrawingML fixtures: no private document or engine exporter."""
from pathlib import Path
import struct
import base64
import subprocess
import sys
import zlib
import zipfile
import xml.etree.ElementTree as ET
from notes import fixture as notes_fixture, packed, OFFICE, CTYPE
from packages import W, R, run

WP = 'http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing'
A = 'http://schemas.openxmlformats.org/drawingml/2006/main'
PIC = 'http://schemas.openxmlformats.org/drawingml/2006/picture'


def png():
    """Independent tiny RGBA PNG with transparency and no codec dependency."""
    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 2, 1, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(b'\0\xff\0\0\xff\0\xff\0\x80')) + chunk(b'IEND', b'')


def fixture():
    """Relocated header, arbitrary prefixes/relationship IDs and two PNG slots."""
    parts = notes_fixture()
    def image(identity, transform=''):
        return f'<q:r><q:drawing><d:inline><d:extent cx="304800" cy="152400"/><d:docPr id="{identity}" name="Logo" title="Synthetic title" descr="Synthetic description"/><g:graphic><g:graphicData uri="{PIC}"><p:pic><p:nvPicPr><p:cNvPr id="1" name="Logo"/><p:cNvPicPr/></p:nvPicPr><p:blipFill><g:blip r:embed="image{identity}"/><g:stretch><g:fillRect/></g:stretch></p:blipFill><p:spPr><g:xfrm {transform}/><g:prstGeom prst="rect"><g:avLst/></g:prstGeom></p:spPr></p:pic></g:graphicData></g:graphic></d:inline></q:drawing></q:r>'
    second_image=image(2, 'rot="10800000" flipH="1" flipV="1"')
    header = f'<q:hdr xmlns:q="{W}" xmlns:r="{OFFICE}" xmlns:d="{WP}" xmlns:g="{A}" xmlns:p="{PIC}"><q:p><q:pPr><q:tabs><q:tab q:val="center" q:pos="2400"/><q:tab q:val="right" q:pos="4800"/></q:tabs></q:pPr><q:r><q:t>HEADER_SYNTHETIC</q:t></q:r>{image(1)}{second_image}</q:p><q:p/></q:hdr>'
    parts['headers/default.xml'] = header
    first_image=image(1)
    body_picture=f'<q:p xmlns:d="{WP}" xmlns:g="{A}" xmlns:p="{PIC}">{first_image}</q:p>'
    parts['content/main.xml']=parts['content/main.xml'].replace('</q:body>',body_picture+'</q:body>')
    parts['content/_rels/main.xml.rels']=parts['content/_rels/main.xml.rels'].replace('</Relationships>',f'<Relationship Id="image1" Type="{OFFICE}/image" Target="../media/one.png"/></Relationships>')
    parts['headers/_rels/default.xml.rels'] = f'<Relationships xmlns="{R}"><Relationship Id="image1" Type="{OFFICE}/image" Target="../media/one.png"/><Relationship Id="image2" Type="{OFFICE}/image" Target="../media/two.png"/></Relationships>'
    parts['media/one.png'] = png()
    parts['media/two.png'] = png()
    parts['content/_rels/main.xml.rels'] = parts['content/_rels/main.xml.rels'].replace('</Relationships>', f'<Relationship Id="defaultHeader" Type="{OFFICE}/header" Target="../headers/default.xml"/></Relationships>')
    parts['content/main.xml'] = parts['content/main.xml'].replace('</q:body>', '<q:sectPr><q:headerReference q:type="default" r:id="defaultHeader"/><q:pgMar q:header="480"/></q:sectPr></q:body>')
    parts['[Content_Types].xml'] = parts['[Content_Types].xml'].replace('</Types>', f'<Override PartName="/headers/default.xml" ContentType="{CTYPE}header+xml"/><Default Extension="png" ContentType="image/png"/></Types>')
    return parts


def verify(path):
    """Inspect exported semantics independently, including local resource edges."""
    with zipfile.ZipFile(path) as archive:
        assert archive.testzip() is None
        root = ET.fromstring(archive.read('word/header.xml'))
        assert ''.join(root.itertext()) == 'HEADER_SYNTHETIC'
        assert len(root.findall(f'{{{W}}}p')) == 2
        assert len(root.findall(f'.//{{{W}}}drawing')) == 2
        assert len(root.findall(f'.//{{{W}}}tab')) == 2
        assert [node.get(f'{{{W}}}val') for node in root.findall(f'.//{{{W}}}tab')] == ['center', 'right']
        assert all(node.get('descr') == 'Synthetic description' for node in root.findall(f'.//{{{WP}}}docPr'))
        refs = {node.get(f'{{{OFFICE}}}embed') for node in root.findall(f'.//{{{A}}}blip')}
        rels = ET.fromstring(archive.read('word/_rels/header.xml.rels'))
        assert refs == {node.get('Id') for node in rels}
        media = [archive.read('word/' + node.get('Target')) for node in rels]
        assert all(value.startswith(b'\x89PNG') for value in media)
        main = ET.fromstring(archive.read('word/document.xml'))
        assert len(main.findall(f'.//{{{W}}}headerReference')) == 1
        assert len(main.findall(f'.//{{{W}}}drawing')) == 1
        assert len(main.findall(f'.//{{{W}}}footnoteReference')) == 2
        assert len(main.findall(f'.//{{{W}}}endnoteReference')) == 1
        assert main.find(f'.//{{{W}}}pgMar').get(f'{{{W}}}header') == '480'
        return media


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    source = folder / 'source.docx'
    source.write_bytes(packed(fixture()))
    previous = source
    prior_media = None
    for cycle in range(2):
        output = folder / f'saved-{cycle}.docx'
        run(executable, 'inspect', previous, output)
        media = verify(output)
        if prior_media is not None:
            assert media == prior_media
        prior_media = media
        previous = output
    # Independently generated two-pixel JPEG deliberately uses a PNG resource name.
    parts=fixture();parts['media/one.png']=base64.b64decode('/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAMCAgMCAgMDAwMEAwMEBQgFBQQEBQoHBwYIDAoMDAsKCwsNDhIQDQ4RDgsLEBYQERMUFRUVDA8XGBYUGBIUFRT/2wBDAQMEBAUEBQkFBQkUDQsNFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBT/wAARCAABAAIDASIAAhEBAxEB/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwD5Eooor7g+MP/Z')
    path=folder/'jpeg-misnamed.docx';path.write_bytes(packed(parts));output=folder/'jpeg-saved.docx'
    run(executable,'inspect',path,output);verify(output)
    cases = [
        ('missing-header-id', 'content/main.xml', 'r:id="defaultHeader"', '', 1, None),
        ('duplicate-id', 'headers/_rels/default.xml.rels', 'Id="image2"', 'Id="image1"', 1, None),
        ('external-image', 'headers/_rels/default.xml.rels', 'Id="image1"', 'Id="image1" TargetMode="External"', 1, None),
        ('escape', 'headers/_rels/default.xml.rels', '../media/one.png', '../../../one.png', 1, None),
        ('wrong-image-type', '[Content_Types].xml', 'image/png', 'application/xml', 1, None),
        ('wrong-header-type', '[Content_Types].xml', CTYPE+'header+xml', CTYPE+'styles+xml', 1, None),
        ('rotation', 'headers/default.xml', '<g:xfrm />', '<g:xfrm rot="5400000"/>', 3, 'picture-transform'),
        ('cropping', 'headers/default.xml', '<g:stretch>', '<g:srcRect l="50"/><g:stretch>', 3, 'picture-transform'),
        ('floating', 'headers/default.xml', 'd:inline', 'd:anchor', 3, 'floating-picture'),
        ('even-page', 'content/main.xml', 'q:type="default"', 'q:type="even"', 3, 'header-variant'),
    ]
    for name, part, old, new, expected, code in cases:
        parts = fixture()
        assert old in parts[part], name
        parts[part] = parts[part].replace(old, new)
        path = folder / (name+'.docx'); path.write_bytes(packed(parts))
        run(executable, 'inspect', path, expected=expected, code=code)
    for name in ['missing-pixels', 'corrupt-pixels']:
        parts = fixture()
        if name == 'missing-pixels':
            del parts['media/one.png']
        else:
            parts['media/one.png'] = b'not PNG'
        path = folder / (name+'.docx'); path.write_bytes(packed(parts))
        run(executable, 'inspect', path, expected=1)
    # Tiny compressed grayscale resources must not admit unbounded decoded RGBA.
    def chunk(kind, body):
        return struct.pack('>I',len(body))+kind+body+struct.pack('>I',zlib.crc32(kind+body))
    oversized=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4000,4000,8,0,0,0,0))+chunk(b'IDAT',zlib.compress(bytes(4001*4000)))+chunk(b'IEND',b'')
    parts=fixture();parts['media/one.png']=oversized
    path=folder/'decoded-budget.docx';path.write_bytes(packed(parts))
    # Repeated placements share one decoded resource; a second distinct large
    # resource still exceeds the unchanged aggregate 64 MiB limit.
    run(executable, 'inspect', path)
    parts['media/two.png']=oversized
    path=folder/'decoded-unique-budget.docx';path.write_bytes(packed(parts))
    rejected=subprocess.run([str(executable),'inspect',str(path)],capture_output=True,text=True,timeout=20)
    assert rejected.returncode==1 and 'decoded images exceed' in rejected.stderr
    print('PASS independent repeating header, PNG pictures, notes, two cycles and malformed/loss controls')


if __name__ == '__main__':
    qualify(Path(sys.argv[1]), Path(sys.argv[2]))
