# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent Python ZIP/XML inputs and checks around the installed C++ API."""
import io
from pathlib import Path
import subprocess
import sys
import zipfile
import xml.etree.ElementTree as ET

W = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
R = "http://schemas.openxmlformats.org/package/2006/relationships"
T = "http://schemas.openxmlformats.org/package/2006/content-types"


def package(body, prefix="x", extra=(), main_prefix=""):
    """Use unrelated part names and prefixes to catch filename/prefix assumptions."""
    document = f'<{prefix}:document xmlns:{prefix}="{W}"><{prefix}:body>{body}</{prefix}:body></{prefix}:document>'
    relationships = f'<Relationships xmlns="{R}"><Relationship Id="main" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="content/main.xml"/></Relationships>'
    types = f'<Types xmlns="{T}"><Override PartName="/content/main.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>'
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, value in [("_rels/.rels", relationships), ("[Content_Types].xml", types), ("content/main.xml", main_prefix + document), *extra]:
            archive.writestr(name, value)
    return output.getvalue()


def run(executable, *args, expected=0, code=None):
    result = subprocess.run([str(executable), *map(str, args)], capture_output=True, encoding="utf-8", errors="replace", timeout=20)
    if result.returncode != expected or (code and code not in result.stdout):
        raise AssertionError(f"{args}: exit {result.returncode}\n{result.stdout}\n{result.stderr}")
    return result.stdout


def qualify(executable, folder):
    folder.mkdir(parents=True, exist_ok=True)
    run(executable, folder / "native")
    # Verify C++ output through a different ZIP and XML implementation.
    with zipfile.ZipFile(folder / "native/docx-tables.docx") as archive:
        assert archive.testzip() is None
        root = ET.fromstring(archive.read("word/document.xml"))
        assert len(root.findall(f".//{{{W}}}tbl")) == 2
        assert root.find(f".//{{{W}}}gridSpan") is not None
        assert root.find(f".//{{{W}}}vMerge") is not None
        assert root.find(f".//{{{W}}}tblHeader") is not None
        assert root.find(f".//{{{W}}}bookmarkStart").get(f"{{{W}}}name") == "SyntheticBookmark"
        assert "Nested text" in "".join(root.itertext())
    text = "Café &amp; 世界"
    good = package(f'<x:p><x:r><x:t>{text}</x:t><x:tab/><x:t>tab</x:t><x:br/><x:t>line</x:t></x:r></x:p>')
    input_path, output_path = folder / "alternate-part.docx", folder / "converted.docx"
    input_path.write_bytes(good)
    run(executable, "inspect", input_path, output_path)
    with zipfile.ZipFile(output_path) as archive:
        root = ET.fromstring(archive.read("word/document.xml"))
        assert "Café & 世界tabline" == "".join(root.itertext())
        assert root.find(f".//{{{W}}}tab") is not None and root.find(f".//{{{W}}}br") is not None
    cases = {
        "not-zip": (b"Not a ZIP", 1, None),
        "traversal": (package('<x:p/>', extra=[("../outside", "bad")]), 1, None),
        "duplicate-case": (package('<x:p/>', extra=[("CONTENT/MAIN.XML", "bad")]), 1, None),
        "macro": (package('<x:p/>', extra=[("word/vbaProject.bin", "bad")]), 1, None),
        "doctype": (package('<x:p/>', main_prefix='<!DOCTYPE x:document [<!ENTITY x "bad">]>'), 1, None),
        "numbering": (package('<x:p><x:pPr><x:numPr/></x:pPr></x:p>'), 3, "style-numbering"),
        "image": (package('<x:p><x:r><x:drawing/></x:r></x:p>'), 3, "floating-picture"),
        "floating": (package('<x:tbl><x:tblPr><x:tblpPr/></x:tblPr><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid><x:tr><x:tc><x:p/></x:tc></x:tr></x:tbl>'), 3, "floating-table"),
        "floating-negative": (package('<x:tbl><x:tblPr><x:tblpPr x:horzAnchor="margin" x:vertAnchor="margin" x:tblpX="-1" x:tblpY="0"/></x:tblPr><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid><x:tr><x:tc><x:p/></x:tc></x:tr></x:tbl>'), 3, "floating-table"),
        # Normalizations that keep the visible result are information, not omissions.
        "theme-color": (package('<x:p><x:r><x:rPr><x:color x:val="2F5496" x:themeColor="accent1"/></x:rPr><x:t>Heading</x:t></x:r></x:p>'), 0, "INFO theme-color"),
        "autofit": (package('<x:tbl><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid><x:tr><x:tc><x:p/></x:tc></x:tr></x:tbl>'), 0, "INFO table-autofit"),
    }
    for name, (data, expected, code) in cases.items():
        path = folder / (name + ".docx")
        path.write_bytes(data)
        run(executable, "inspect", path, expected=expected, code=code)
    # Explicit opt-in still reports omissions; strict remains the default.
    run(executable, "inspect", folder / "numbering.docx", folder / "lossy.docx", "lossy", code="style-numbering")
    # Independent XML check: a real numeric margin table remains a table,
    # whereas explicitly accepted unsupported coordinates are reported/omitted.
    floating = folder / "floating-margin.docx"
    floating.write_bytes(package('<x:tbl><x:tblPr><x:tblpPr x:horzAnchor="margin" x:vertAnchor="margin" x:tblpX="120" x:tblpY="480" x:leftFromText="60" x:rightFromText="180"/></x:tblPr><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid><x:tr><x:tc><x:p/></x:tc></x:tr></x:tbl>'))
    saved = folder / "floating-margin-saved.docx"
    run(executable, "inspect", floating, saved)
    with zipfile.ZipFile(saved) as archive:
        root = ET.fromstring(archive.read("word/document.xml"))
        position = root.find(f".//{{{W}}}tblpPr")
        assert position is not None
        assert position.attrib[f"{{{W}}}tblpX"] == "120" and position.attrib[f"{{{W}}}tblpY"] == "480"
        assert position.attrib[f"{{{W}}}leftFromText"] == "60" and position.attrib[f"{{{W}}}rightFromText"] == "180"
        assert len(root.findall(f".//{{{W}}}tbl")) == 1 and root.find(f".//{{{W}}}drawing") is None
    normalized = folder / "floating-negative-normalized.docx"
    run(executable, "inspect", folder / "floating-negative.docx", normalized, "lossy", code="floating-table")
    with zipfile.ZipFile(normalized) as archive:
        root = ET.fromstring(archive.read("word/document.xml"))
        assert root.find(f".//{{{W}}}tblpPr") is None and root.find(f".//{{{W}}}tbl") is not None
    # Word accepts a main-part extension Default; explicit overrides still win.
    base = package('<x:p><x:r><x:t>Default type</x:t></x:r></x:p>')
    with zipfile.ZipFile(io.BytesIO(base)) as archive:
        parts = {name: archive.read(name) for name in archive.namelist()}
    main_type = "application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"
    def content_case(name, entries, status):
        output = io.BytesIO()
        with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
            for part, data in parts.items():
                archive.writestr(part, f'<Types xmlns="{T}">{entries}</Types>'.encode() if part == "[Content_Types].xml" else data)
        path = folder / (name + ".docx"); path.write_bytes(output.getvalue())
        run(executable, "inspect", path, expected=status)
    content_case("default-main-type", f'<Default Extension="XML" ContentType="{main_type}"/>', 0)
    content_case("override-main-type", f'<Default Extension="xml" ContentType="application/xml"/><Override PartName="/content/main.xml" ContentType="{main_type}"/>', 0)
    content_case("invalid-main-override", f'<Default Extension="xml" ContentType="{main_type}"/><Override PartName="/content/main.xml" ContentType="application/xml"/>', 1)
    content_case("duplicate-main-default", f'<Default Extension="xml" ContentType="{main_type}"/><Default Extension="XML" ContentType="{main_type}"/>', 1)
    content_case("duplicate-main-override", f'<Override PartName="/content/main.xml" ContentType="{main_type}"/><Override PartName="/content/main.xml" ContentType="{main_type}"/>', 1)
    # Whitespace is interpreted before canonical offsets; visible repeated spaces
    # survive default mode, literal tabs become spaces, explicit tabs remain tabs.
    space_source = folder / "run-whitespace.docx"
    space_source.write_bytes(package('<x:p><x:r><x:t xml:space="preserve">\tA\t\tline  with\txml:space="preserve" </x:t><x:br/><x:t>\tA\t\tline  without\txml:space </x:t><x:tab/><x:t>tail</x:t></x:r></x:p>'))
    space_saved = folder / "run-whitespace-saved.docx"
    run(executable, "inspect", space_source, space_saved)
    with zipfile.ZipFile(space_saved) as archive:
        paragraph = ET.fromstring(archive.read("word/document.xml")).find(f".//{{{W}}}p")
        text = ''.join((node.text or '') if node.tag == f'{{{W}}}t' else '\t' if node.tag == f'{{{W}}}tab' else '\n' if node.tag == f'{{{W}}}br' else '' for node in paragraph.iter())
    assert text == '\tA\t\tline  with\txml:space="preserve" \nA  line  without xml:space\ttail'
    run(executable, "compare", space_source, space_saved)
    qualify_note_policy(executable, folder)
    qualify_character_styles(executable, folder)
    qualify_saved_grids(executable, folder)
    qualify_theme_fallbacks(executable, folder)
    qualify_percentage_compatibility(executable, folder)
    qualify_outline_levels(executable, folder)
    qualify_signed_indents(executable, folder)
    qualify_contextual(executable, folder)
    qualify_hyperlinks(executable, folder)
    qualify_numbering(executable, folder)
    qualify_ligatures(executable, folder)
    print("PASS independent ZIP/XML, alternate OPC/prefix, hostile inputs and explicit omission contracts")


def qualify_ligatures(executable, folder):
    """Independent w14 namespaces, explicit none, defaults and inherited policies."""
    extended='http://schemas.microsoft.com/office/word/2010/wordml'
    names=['none','standard','contextual','standardContextual','historical','standardHistorical','contextualHistorical',
           'standardContextualHistorical','discretional','standardDiscretional','contextualDiscretional',
           'standardContextualDiscretional','historicalDiscretional','standardHistoricalDiscretional','contextualHistoricalDiscretional','all']
    body=lambda prop:f'<x:p><x:r><x:rPr xmlns:q="{extended}">{prop}</x:rPr><x:t>office affinity</x:t></x:r></x:p>'
    for mode in names:
        source=folder/('ligature-'+mode+'.docx');saved=folder/('ligature-'+mode+'-saved.docx')
        source.write_bytes(package(body(f'<q:ligatures q:val="{mode}"/>')));run(executable,'inspect',source,saved);run(executable,'compare',source,saved)
        with zipfile.ZipFile(saved) as archive:
            doc=ET.fromstring(archive.read('word/document.xml'));nodes=doc.findall('.//{'+extended+'}ligatures')
            assert nodes and nodes[-1].get('{'+extended+'}val')==mode
            assert 'w14' in doc.get('{http://schemas.openxmlformats.org/markup-compatibility/2006}Ignorable','').split()
            assert ''.join(doc.itertext())=='office affinity'
    office='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
    rel=f'<Relationships xmlns="{R}"><Relationship Id="s" Type="{office}/styles" Target="styles.xml"/></Relationships>'
    styles=f'<x:styles xmlns:x="{W}" xmlns:q="{extended}"><x:docDefaults><x:rPrDefault><x:rPr><q:ligatures q:val="standardContextual"/></x:rPr></x:rPrDefault></x:docDefaults><x:style x:type="paragraph" x:styleId="Base"><x:name x:val="Base"/><x:rPr><q:ligatures q:val="all"/></x:rPr></x:style><x:style x:type="paragraph" x:styleId="Child"><x:name x:val="Child"/><x:basedOn x:val="Base"/><x:rPr><q:ligatures q:val="none"/></x:rPr></x:style></x:styles>'
    source=folder/'ligature-inherited.docx';saved=folder/'ligature-inherited-saved.docx'
    source.write_bytes(package('<x:p><x:r><x:t>Default</x:t></x:r></x:p><x:p><x:pPr><x:pStyle x:val="Child"/></x:pPr><x:r><x:t>Override</x:t></x:r></x:p>',extra=[('content/_rels/main.xml.rels',rel),('content/styles.xml',styles)]))
    run(executable,'inspect',source,saved);run(executable,'compare',source,saved)
    for label,prop,expected,code in [
        ('missing','<q:ligatures/>',1,None),
        ('duplicate','<q:ligatures q:val="none"/><q:ligatures q:val="all"/>',1,None),
        ('unknown','<q:ligatures q:val="future"/>',3,'ligature-mode'),
        ('extra','<q:ligatures q:val="none" q:future="1"/>',3,'ligature-property'),
        ('wrong-word-namespace','<x:ligatures x:val="none"/>',3,'unsupported-property'),
        ('wrong-value-namespace','<q:ligatures x:val="none"/>',1,None)]:
        source=folder/('ligature-'+label+'.docx');source.write_bytes(package(body(prop)));run(executable,'inspect',source,expected=expected,code=code)


def qualify_numbering(executable, folder):
    """Independent used-level XML and semantic continuation, not literal numbers."""
    office='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
    rel=f'<Relationships xmlns="{R}"><Relationship Id="n" Type="{office}/numbering" Target="lists.xml"/></Relationships>'
    definitions=f'<x:numbering xmlns:x="{W}"><x:abstractNum x:abstractNumId="2"><x:multiLevelType x:val="hybridMultilevel"/><x:lvl x:ilvl="0"><x:start x:val="7"/><x:numFmt x:val="decimal"/><x:lvlText x:val="(%1)"/><x:pPr><x:ind x:left="720" x:hanging="360"/></x:pPr></x:lvl><x:lvl x:ilvl="1"><x:numFmt x:val="lowerRoman"/></x:lvl></x:abstractNum><x:num x:numId="8"><x:abstractNumId x:val="2"/></x:num><x:num x:numId="9"><x:abstractNumId x:val="2"/><x:lvlOverride x:ilvl="0"><x:startOverride x:val="1"/></x:lvlOverride></x:num></x:numbering>'
    paragraph=lambda text,num: f'<x:p><x:pPr><x:numPr><x:ilvl x:val="0"/><x:numId x:val="{num}"/></x:numPr></x:pPr><x:r><x:t>{text}</x:t></x:r></x:p>'
    body=paragraph('First',8)+'<x:p><x:r><x:t>Gap</x:t></x:r></x:p>'+paragraph('Second',8)+paragraph('Restart',9)
    source=folder/'numbered.docx';saved=folder/'numbered-saved.docx'
    extras=lambda data:[('content/_rels/main.xml.rels',rel),('content/lists.xml',data)]
    source.write_bytes(package(body,extra=extras(definitions)));run(executable,'inspect',source,saved);run(executable,'compare',source,saved)
    with zipfile.ZipFile(saved) as archive:
        doc=ET.fromstring(archive.read('word/document.xml'));nodes=doc.findall(f'.//{{{W}}}numPr')
        assert len(nodes)==3 and nodes[0].find(f'{{{W}}}numId').attrib==nodes[1].find(f'{{{W}}}numId').attrib
        assert ''.join(doc.itertext())=='FirstGapSecondRestart'
        num=ET.fromstring(archive.read('word/numbering.xml'));assert len(num.findall(f'{{{W}}}num'))==2
    # A Symbol round bullet is intentionally normalized to a Unicode bullet.
    bullet=definitions.replace('x:val="decimal"','x:val="bullet"').replace('x:val="(%1)"','x:val="&#xf0b7;"').replace('<x:pPr>','<x:rPr><x:rFonts x:ascii="Symbol" x:hAnsi="Symbol"/></x:rPr><x:pPr>')
    source=folder/'bulleted.docx';source.write_bytes(package(paragraph('Bullet',8),extra=extras(bullet)));run(executable,'inspect',source,folder/'bulleted-saved.docx');run(executable,'compare',source,folder/'bulleted-saved.docx')
    for name,data,expected,code in [
        ('missing-instance',definitions.replace('x:numId="8"','x:numId="80"'),1,None),
        ('duplicate',definitions.replace('</x:numbering>','<x:num x:numId="8"><x:abstractNumId x:val="2"/></x:num></x:numbering>'),1,None),
        ('omitted-start',definitions.replace('<x:start x:val="7"/>',''),3,'numbering-format'),
        ('roman',definitions.replace('x:val="decimal"','x:val="upperRoman"'),3,'numbering-format'),
        ('suffix',definitions.replace('<x:start x:val="7"/>','<x:start x:val="7"/><x:suff x:val="space"/>'),3,'numbering-format')]:
        path=folder/('numbering-'+name+'.docx');path.write_bytes(package(body,extra=extras(data)));run(executable,'inspect',path,expected=expected,code=code)
    path=folder/'multilevel.docx';path.write_bytes(package(body.replace('x:val="0"','x:val="1"'),extra=extras(definitions)));run(executable,'inspect',path,expected=3,code='numbering-format')


def qualify_hyperlinks(executable, folder):
    """Independent external/internal XML, UTF-8 ranges and hostile relationship data."""
    office='http://schemas.openxmlformats.org/officeDocument/2006/relationships'
    rel=f'<Relationships xmlns="{R}"><Relationship Id="mail" Type="{office}/hyperlink" Target="mailto:example@example.invalid?subject=A&amp;body=B" TargetMode="External"/></Relationships>'
    body=f'<x:p xmlns:h="{office}"><x:r><x:t>Before </x:t></x:r><x:hyperlink h:id="mail" x:tooltip="Mail info" x:history="1"><x:r><x:t>caf&#233;</x:t></x:r><x:r><x:rPr><x:i/></x:rPr><x:t> link</x:t></x:r></x:hyperlink><x:r><x:t> after</x:t></x:r></x:p>'
    source=folder/'hyperlinks.docx';saved=folder/'hyperlinks-saved.docx'
    source.write_bytes(package(body,extra=[('content/_rels/main.xml.rels',rel)]))
    run(executable,'inspect',source,saved);run(executable,'compare',source,saved)
    with zipfile.ZipFile(saved) as archive:
        doc=ET.fromstring(archive.read('word/document.xml'));nodes=doc.findall(f'.//{{{W}}}hyperlink')
        assert nodes and all(n.get(f'{{{W}}}tooltip')=='Mail info' for n in nodes)
        relationships=ET.fromstring(archive.read('word/_rels/document.xml.rels'))
        links=[n for n in relationships if n.get('Type')==office+'/hyperlink']
        assert len(links)==1 and links[0].get('Target')=='mailto:example@example.invalid?subject=A&body=B' and links[0].get('TargetMode')=='External'
    internal=folder/'internal-hyperlink.docx';internal.write_bytes(package('<x:p><x:bookmarkStart x:id="0" x:name="top"/><x:r><x:t>Top</x:t></x:r><x:bookmarkEnd x:id="0"/><x:hyperlink x:anchor="top"><x:r><x:t>Jump</x:t></x:r></x:hyperlink></x:p>'))
    run(executable,'inspect',internal,folder/'internal-saved.docx');run(executable,'compare',internal,folder/'internal-saved.docx')
    for name,value in [('missing',rel.replace('Id="mail"','Id="other"')),('duplicate',rel.replace('</Relationships>',rel[rel.index('<Relationship Id='):rel.index('</Relationships>')]+'</Relationships>')),('wrong-role',rel.replace('/hyperlink','/image')),('internal-target',rel.replace('TargetMode="External"','TargetMode="Internal"'))]:
        bad=folder/('hyperlink-'+name+'.docx');bad.write_bytes(package(body,extra=[('content/_rels/main.xml.rels',value)]));run(executable,'inspect',bad,expected=1)


def qualify_contextual(executable, folder):
    """Independent XML true/false/inherited contextual mapping and legacy guard."""
    for value in ['', ' x:val="true"', ' x:val="0"']:
        source=folder/('context-'+str(len(value))+'.docx'); saved=source.with_name(source.stem+'-saved.docx')
        source.write_bytes(package(f'<x:p><x:pPr><x:contextualSpacing{value}/></x:pPr><x:r><x:t>Context</x:t></x:r></x:p>'))
        result=run(executable,'inspect',source,saved)
        assert 'UNSUPPORTED' not in result
        run(executable,'compare',source,saved)
        with zipfile.ZipFile(saved) as archive:
            nodes=ET.fromstring(archive.read('word/document.xml')).findall(f'.//{{{W}}}contextualSpacing')
            if '"0"' in value:
                assert not nodes or nodes[0].get(f'{{{W}}}val')=='0'  # May omit the ordinary default.
            else:
                assert nodes and nodes[0].get(f'{{{W}}}val')=='1'
    settings=f'<x:settings xmlns:x="{W}"><x:compat><x:allowSpaceOfSameStyleInTable/></x:compat></x:settings>'
    rel=f'<Relationships xmlns="{R}"><Relationship Id="settings" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/settings" Target="settings.xml"/></Relationships>'
    source=folder/'context-legacy.docx'
    source.write_bytes(package('<x:p/>',extra=[('content/_rels/main.xml.rels',rel),('content/settings.xml',settings)]))
    run(executable,'inspect',source,expected=3,code='contextual-spacing-table-compatibility')


def qualify_signed_indents(executable, folder):
    """Signed physical paragraph sides survive direct/named export unchanged."""
    properties='<x:ind x:start="-142" x:end="-284" x:hanging="72"/>'
    rel=f'<Relationships xmlns="{R}"><Relationship Id="styles" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/></Relationships>'
    styles=f'<x:styles xmlns:x="{W}"><x:style x:type="paragraph" x:styleId="Outdent"><x:name x:val="Outdent"/><x:pPr>{properties}</x:pPr></x:style></x:styles>'
    for name,ppr,extra in [('direct',properties,[]),('named','<x:pStyle x:val="Outdent"/>',[("content/_rels/main.xml.rels",rel),("content/styles.xml",styles)])]:
        source=folder/('signed-'+name+'.docx'); saved=folder/('signed-'+name+'-saved.docx')
        source.write_bytes(package(f'<x:p><x:pPr>{ppr}</x:pPr><x:r><x:t>Margin text</x:t></x:r></x:p>',extra=extra))
        result=run(executable,'inspect',source,saved)
        assert 'negative-paragraph-indent' not in result
        run(executable,'compare',source,saved)
        with zipfile.ZipFile(saved) as archive:
            found=[]
            for part in ['word/document.xml','word/styles.xml']:
                root=ET.fromstring(archive.read(part))
                found.extend(root.findall(f'.//{{{W}}}ind'))
            assert any(n.get(f'{{{W}}}left')=='-142' and n.get(f'{{{W}}}right')=='-284' and n.get(f'{{{W}}}hanging')=='72' for n in found)
    for name,ppr in [('overflow','<x:ind x:start="-2147483649"/>'),('invalid','<x:ind x:end="oops"/>'),('spacing','<x:spacing x:before="-1"/>')]:
        source=folder/('signed-bad-'+name+'.docx'); source.write_bytes(package(f'<x:p><x:pPr>{ppr}</x:pPr></x:p>'))
        run(executable,'inspect',source,expected=1)


def qualify_character_styles(executable, folder):
    """A character style is flattened into direct formatting; a cyclic chain rejects."""
    styles_rel = f'<Relationships xmlns="{R}"><Relationship Id="s" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/></Relationships>'

    def styles(extra=""):
        return (f'<x:styles xmlns:x="{W}">'
                '<x:style x:type="character" x:styleId="Strong"><x:name x:val="Strong"/><x:rPr><x:b/></x:rPr></x:style>'
                '<x:style x:type="character" x:styleId="Accent"><x:name x:val="Accent"/><x:basedOn x:val="Strong"/><x:rPr><x:i/><x:color x:val="C00000"/></x:rPr></x:style>'
                + extra + '</x:styles>')

    def build(extra="", style="Accent"):
        body = (f'<x:p><x:r><x:t xml:space="preserve">Plain </x:t></x:r><x:r><x:rPr><x:rStyle x:val="{style}"/></x:rPr><x:t>Styled</x:t></x:r></x:p>')
        return package(body, extra=[("content/styles.xml", styles(extra)), ("content/_rels/main.xml.rels", styles_rel)])

    source, converted = folder / "character-style.docx", folder / "character-style-converted.docx"
    source.write_bytes(build())
    output = run(executable, "inspect", source, converted, code="INFO character-style-link")
    assert "flattened" in output
    with zipfile.ZipFile(converted) as archive:
        root = ET.fromstring(archive.read("word/document.xml"))
    runs = {"".join(r.itertext()): r for r in root.iter(f"{{{W}}}r")}
    props = runs["Styled"].find(f"{{{W}}}rPr")
    assert props is not None and props.find(f"{{{W}}}b") is not None and props.find(f"{{{W}}}i") is not None
    assert props.find(f"{{{W}}}color").get(f"{{{W}}}val") == "C00000"
    plain = runs["Plain "].find(f"{{{W}}}rPr")
    assert plain is None or plain.find(f"{{{W}}}b") is None, "A plain run inherited the character style"
    # A character style toggles an already-bold/italic paragraph base. Direct
    # run properties apply afterwards and may restore bold independently.
    parent = '<x:style x:type="paragraph" x:styleId="Parent"><x:name x:val="Parent"/><x:rPr><x:b/><x:i/></x:rPr></x:style>'
    body = '<x:p><x:pPr><x:pStyle x:val="Parent"/></x:pPr><x:r><x:rPr><x:rStyle x:val="Accent"/></x:rPr><x:t>Toggle off</x:t></x:r><x:r><x:rPr><x:rStyle x:val="Accent"/><x:b/></x:rPr><x:t>Direct wins</x:t></x:r></x:p>'
    toggle = folder / "character-style-toggle.docx"
    toggle.write_bytes(package(body, extra=[("content/styles.xml", styles(parent)), ("content/_rels/main.xml.rels", styles_rel)]))
    for cycle in range(2):
        target = folder / f"character-style-toggle-{cycle}.docx"; run(executable, "inspect", toggle, target)
        with zipfile.ZipFile(target) as archive:
            root = ET.fromstring(archive.read("word/document.xml"))
        runs = {"".join(r.itertext()): r for r in root.iter(f"{{{W}}}r")}
        properties = runs["Toggle off"].find(f"{{{W}}}rPr")
        assert properties.find(f"{{{W}}}b").get(f"{{{W}}}val") == '0'
        assert properties.find(f"{{{W}}}i").get(f"{{{W}}}val") == '0'
        properties = runs["Direct wins"].find(f"{{{W}}}rPr")
        bold = properties.find(f"{{{W}}}b")
        assert bold is None or bold.get(f"{{{W}}}val", '1') != '0'
        assert properties.find(f"{{{W}}}i").get(f"{{{W}}}val") == '0'
        toggle = target
    cyclic = folder / "character-style-cycle.docx"
    cyclic.write_bytes(build('<x:style x:type="character" x:styleId="A"><x:basedOn x:val="B"/></x:style>'
                             '<x:style x:type="character" x:styleId="B"><x:basedOn x:val="A"/></x:style>', style="A"))
    run(executable, "inspect", cyclic, expected=1)


def qualify_saved_grids(executable, folder):
    """Saved equal grids must not become full-parent automatic widths on import."""
    def table(widths, fixed=False, nested=""):
        grid = "".join(f'<x:gridCol x:w="{w}"/>' for w in widths)
        properties = '<x:tblW x:type="auto" x:w="0"/>' + ('<x:tblLayout x:type="fixed"/>' if fixed else '')
        cells = ''.join('<x:tc><x:p><x:r><x:t>Small cell</x:t></x:r></x:p>' + (nested if i == 0 else '') + '</x:tc>' for i in range(len(widths)))
        return f'<x:tbl><x:tblPr>{properties}</x:tblPr><x:tblGrid>{grid}</x:tblGrid><x:tr>{cells}</x:tr></x:tbl>'

    cases = [('one-autofit', table([2000]), ['2000']),
             ('equal-autofit', table([1000, 1000]), ['1000', '1000']),
             ('equal-fixed', table([1000, 1000], True), ['1000', '1000']),
             ('nested-autofit', table([4000], True, table([2000])), ['4000', '2000'])]
    for name, body, expected in cases:
        source, converted = folder / (name + '.docx'), folder / (name + '-converted.docx')
        source.write_bytes(package(body))
        run(executable, 'inspect', source, converted)
        again = folder / (name + '-second.docx')
        run(executable, 'inspect', converted, again)
        for path in [converted, again]:
            with zipfile.ZipFile(path) as archive:
                root = ET.fromstring(archive.read('word/document.xml'))
            assert [n.get(f'{{{W}}}w') for n in root.findall(f'.//{{{W}}}gridCol')] == expected, name


def qualify_theme_fallbacks(executable, folder):
    """Only a real RGB fallback may be called informational preservation."""
    def cell(properties):
        return ('<x:tbl><x:tblPr><x:tblLayout x:type="fixed"/></x:tblPr><x:tblGrid><x:gridCol x:w="2000"/></x:tblGrid>'
                '<x:tr><x:tc><x:tcPr>' + properties + '</x:tcPr><x:p/></x:tc></x:tr></x:tbl>')

    def run_body(properties):
        return '<x:p><x:r><x:rPr>' + properties + '</x:rPr><x:t>Theme text</x:t></x:r></x:p>'

    cases = [
        ('ink', 'val', 'themeColor', 'theme-color', lambda attrs: run_body('<x:color ' + attrs + '/>')),
        ('underline', 'color', 'themeColor', 'theme-underline-color', lambda attrs: run_body('<x:u x:val="single" ' + attrs + '/>')),
        ('border', 'color', 'themeColor', 'theme-border-color', lambda attrs: cell('<x:tcBorders><x:left x:val="single" ' + attrs + '/></x:tcBorders>')),
        ('cell-fill', 'fill', 'themeFill', 'theme-shading', lambda attrs: cell('<x:shd x:val="clear" ' + attrs + '/>')),
        ('cell-pattern', 'color', 'themeColor', 'theme-shading', lambda attrs: cell('<x:shd x:val="pct25" ' + attrs + '/>')),
        ('run-fill', 'fill', 'themeFill', 'theme-shading', lambda attrs: run_body('<x:shd x:val="clear" ' + attrs + '/>')),
    ]
    for name, value, theme, code, body in cases:
        rgb = 'FFFF00' if name == 'run-fill' else '2F5496'
        source = folder / (name + '-rgb.docx')
        converted = folder / (name + '-rgb-converted.docx')
        source.write_bytes(package(body(f'x:{value}="{rgb}" x:{theme}="accent1"')))
        run(executable, 'inspect', source, converted, code='INFO ' + code)
        with zipfile.ZipFile(converted) as archive:
            root = ET.fromstring(archive.read('word/document.xml'))
        assert any(n.get(f'{{{W}}}{value}') == rgb for n in root.iter()) or (
            name == 'run-fill' and any(n.get(f'{{{W}}}val') == 'yellow' for n in root.findall(f'.//{{{W}}}highlight'))), name
        for fallback in ['auto', None]:
            attrs = (f'x:{value}="{fallback}" ' if fallback else '') + f'x:{theme}="accent1"'
            source = folder / (name + '-' + str(fallback) + '.docx')
            source.write_bytes(package(body(attrs)))
            run(executable, 'inspect', source, expected=3, code='UNSUPPORTED ' + code)
            run(executable, 'inspect', source, folder / (name + '-partial.docx'), 'lossy', code='UNSUPPORTED ' + code)
        source.write_bytes(package(body(f'x:{value}="ZZZZZZ" x:{theme}="accent1"')))
        run(executable, 'inspect', source, expected=1)


def qualify_percentage_compatibility(executable, folder):
    """Modern export is explicit; legacy percentage layout is never silent."""
    with zipfile.ZipFile(folder / 'native/docx-tables.docx') as source:
        seed = {n: source.read(n) for n in source.namelist()}
    settings = ET.fromstring(seed['word/settings.xml'])
    mode = settings.find(f'.//{{{W}}}compatSetting')
    assert mode.get(f'{{{W}}}val') == '15'
    document = ET.fromstring(seed['word/document.xml'])
    width = document.find(f'.//{{{W}}}tblPr/{{{W}}}tblW')
    width.set(f'{{{W}}}type', 'pct'); width.set(f'{{{W}}}w', '3000')
    seed['word/document.xml'] = ET.tostring(document)
    for value in ['15', '12', '14', '99', 'bad', None, 'duplicate']:
        root = ET.fromstring(seed['word/settings.xml'])
        compat = root.find(f'{{{W}}}compat')
        node = compat.find(f'{{{W}}}compatSetting')
        if value is None:
            compat.remove(node)
        elif value == 'duplicate':
            compat.append(ET.fromstring(ET.tostring(node)))
        else:
            node.set(f'{{{W}}}val', value)
        path = folder / ('percent-mode-' + str(value) + '.docx')
        with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as out:
            for name, data in seed.items():
                out.writestr(name, ET.tostring(root) if name == 'word/settings.xml' else data)
        if value == '15':
            run(executable, 'inspect', path)
        elif value in ['bad', 'duplicate']:
            run(executable, 'inspect', path, expected=1)
        else:
            run(executable, 'inspect', path, expected=3, code='UNSUPPORTED table-percent-compatibility')
            converted = folder / ('percent-mode-' + str(value) + '-converted.docx')
            run(executable, 'inspect', path, converted, 'lossy', code='UNSUPPORTED table-percent-compatibility')
            run(executable, 'inspect', converted)


def qualify_outline_levels(executable, folder):
    """Independent XML probes preserve heading/body levels and reject bad values."""
    for level in [0, 1, 8, 9, -1, 10]:
        path = folder / ('outline-' + str(level) + '.docx')
        path.write_bytes(package(f'<x:p><x:pPr><x:outlineLvl x:val="{level}"/></x:pPr><x:r><x:t>Heading</x:t></x:r></x:p>'))
        if level < 0 or level > 9:
            run(executable, 'inspect', path, expected=1)
            run(executable, 'inspect', path, folder / 'invalid-outline.docx', 'lossy', expected=1)
        else:
            converted = folder / ('outline-' + str(level) + '-converted.docx')
            run(executable, 'inspect', path, converted)
            with zipfile.ZipFile(converted) as archive:
                root = ET.fromstring(archive.read('word/document.xml'))
            actual = root.find(f'.//{{{W}}}pPr/{{{W}}}outlineLvl')
            assert (int(actual.get(f'{{{W}}}val')) if actual is not None else 9) == level
    fixed = folder / 'fixed-margin.docx'
    fixed.write_bytes(package('<x:p/><x:sectPr><x:pgMar x:top="-720"/></x:sectPr>'))
    run(executable, 'inspect', fixed, expected=3, code='fixed-page-margins')
    run(executable, 'inspect', fixed, folder / 'fixed-partial.docx', 'lossy', expected=3, code='fixed-page-margins')


def qualify_note_policy(executable, folder):
    """Independent globals/section overrides, Word defaults and strict loss controls."""
    def source(properties, section='', body='<x:p/>'):
        rels = f'<Relationships xmlns="{R}"><Relationship Id="notes" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/settings" Target="note-settings.xml"/></Relationships>'
        settings = f'<x:settings xmlns:x="{W}">{properties}</x:settings>'
        return package(body + ('<x:sectPr>' + section + '</x:sectPr>' if section else ''), extra=[
            ('content/_rels/main.xml.rels', rels), ('content/note-settings.xml', settings)])

    cases = [
        ('default', '<x:footnotePr/><x:endnotePr><x:endnote x:id="-1"/><x:endnote x:id="0"/></x:endnotePr>', '',
         ('decimal', 1, 'continuous', 'pageBottom'), ('lowerRoman', 1, 'continuous', 'sectEnd')),
        ('explicit', '<x:footnotePr><x:pos x:val="beneathText"/><x:numFmt x:val="lowerRoman"/><x:numStart x:val="7"/><x:numRestart x:val="eachPage"/></x:footnotePr><x:endnotePr><x:pos x:val="docEnd"/><x:numFmt x:val="upperRoman"/><x:numStart x:val="49"/><x:numRestart x:val="eachSect"/></x:endnotePr>', '',
         ('lowerRoman', 7, 'eachPage', 'beneathText'), ('upperRoman', 49, 'eachSect', 'docEnd')),
        ('section', '<x:footnotePr><x:numFmt x:val="upperRoman"/><x:numStart x:val="8"/></x:footnotePr>',
         '<x:footnotePr><x:numStart x:val="9"/><x:numRestart x:val="eachSect"/></x:footnotePr><x:endnotePr><x:numFmt x:val="decimal"/></x:endnotePr>',
         ('upperRoman', 9, 'eachSect', 'pageBottom'), ('decimal', 1, 'continuous', 'sectEnd')),
        ('namespace', f'<x:footnotePr><x:numStart xmlns:q="{W}" q:val="65535"/></x:footnotePr>', '',
         ('decimal', 65535, 'continuous', 'pageBottom'), ('lowerRoman', 1, 'continuous', 'sectEnd')),
        ('word-alias', '<x:footnotePr><x:pos x:val="sectEnd"/></x:footnotePr>', '',
         ('decimal', 1, 'continuous', 'beneathText'), ('lowerRoman', 1, 'continuous', 'sectEnd')),
    ]
    for name, properties, section, foot, end in cases:
        path = folder / ('note-policy-' + name + '.docx'); path.write_bytes(source(properties, section))
        output = folder / ('note-policy-' + name + '-saved.docx')
        run(executable, 'inspect', path, output)
        run(executable, 'inspect', output)
        with zipfile.ZipFile(output) as z:
            settings = ET.fromstring(z.read('word/settings.xml'))
        for kind, expected in [('footnote', foot), ('endnote', end)]:
            group = settings.find(f'{{{W}}}{kind}Pr')
            def value(key, default):
                n = group.find(f'{{{W}}}{key}') if group is not None else None
                return n.get(f'{{{W}}}val') if n is not None else default
            actual = (value('numFmt', 'decimal' if kind == 'footnote' else 'lowerRoman'), int(value('numStart', '1')),
                      value('numRestart', 'continuous'), value('pos', 'pageBottom' if kind == 'footnote' else 'sectEnd'))
            assert actual == expected, (name, kind, actual, expected)
    invalid = [
        ('missing', '<x:numStart/>', 1, None),
        ('negative', '<x:numStart x:val="-1"/>', 1, None),
        ('too-large', '<x:numStart x:val="65536"/>', 1, None),
        ('zero', '<x:numStart x:val="0"/>', 3, 'note-start'),
        ('format', '<x:numFmt x:val="lowerLetter"/>', 3, 'note-format'),
        ('restart', '<x:numRestart x:val="unknown"/>', 3, 'note-restart'),
        ('position', '<x:pos x:val="docEnd"/>', 3, 'note-position'),
        ('duplicate', '<x:numStart x:val="2"/><x:numStart x:val="3"/>', 1, None),
        ('extra', '<x:numStart x:val="2" x:extra="1"/>', 3, 'note-property'),
        ('wrong-ns', '<x:numStart xmlns:q="urn:wrong" q:val="2"/>', 1, None),
        ('duplicate-val', f'<x:numStart xmlns:q="{W}" x:val="2" q:val="3"/>', 1, None),
    ]
    for name, prop, status, code in invalid:
        path = folder / ('note-policy-bad-' + name + '.docx'); path.write_bytes(source('<x:footnotePr>' + prop + '</x:footnotePr>'))
        run(executable, 'inspect', path, expected=status, code=code)
    path = folder / 'note-policy-duplicate-group.docx'; path.write_bytes(source('<x:footnotePr/><x:footnotePr/>'))
    run(executable, 'inspect', path, expected=1)
    path = folder / 'note-policy-endnote-page.docx'; path.write_bytes(source('<x:endnotePr><x:numRestart x:val="eachPage"/></x:endnotePr>'))
    run(executable, 'inspect', path, expected=3, code='note-restart')
    path = folder / 'note-policy-still-unsupported.docx'
    path.write_bytes(source('<x:endnotePr/>', body='<x:p><x:r><x:endnoteReference x:id="1"/></x:r></x:p>'))
    run(executable, 'inspect', path, expected=1)


if __name__ == "__main__":
    qualify(Path(sys.argv[1]), Path(sys.argv[2]))
