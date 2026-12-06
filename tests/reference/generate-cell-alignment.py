# SPDX-License-Identifier: LGPL-3.0-or-later
"""Synthetic Word cell-alignment inputs, reusing the existing package generator."""
import argparse
import json
from pathlib import Path
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
W="http://schemas.openxmlformats.org/wordprocessingml/2006/main"
def generate(destination):
    destination.mkdir(parents=True,exist_ok=True)
    cases=[{"id":f"alignment-{kind}-{align}","paragraphs":[{"text":""}],"page":{"width":7200,"height":4200,"margin":300}} for kind in ['row','span'] for align in ['center','bottom']]
    case_file=destination/'cases.json'; case_file.write_text(json.dumps(cases,indent=2)+'\n',encoding='utf-8')
    base=runpy.run_path(str(Path(__file__).with_name('generate.py'))); base['generate'](destination,case_file)
    def element(parent,name,**attrs): return ET.SubElement(parent,f'{{{W}}}{name}',{f'{{{W}}}{key}':str(value) for key,value in attrs.items()})
    def paragraph(text):
        p=ET.Element(f'{{{W}}}p'); props=element(p,'pPr'); element(props,'spacing',before=0,after=0,line=264,lineRule='exact'); element(props,'widowControl',val=0)
        for number,line in enumerate(text.split('\n')):
            run=element(p,'r'); style=element(run,'rPr'); element(style,'rFonts',ascii='Liberation Serif',hAnsi='Liberation Serif'); element(style,'sz',val=22)
            if number: element(run,'br')
            element(run,'t').text=line
        return p
    for case in cases:
        stem=case['id']; kind,align=stem.split('-')[1:]; path=destination/(stem+'.docx')
        with ZipFile(path) as package: parts={name:package.read(name) for name in package.namelist()}
        root=ET.fromstring(parts['word/document.xml']); body=root.find(f'{{{W}}}body'); table=ET.Element(f'{{{W}}}tbl'); props=element(table,'tblPr')
        element(props,'tblW',w=6600,type='dxa'); element(props,'tblLayout',type='fixed'); margins=element(props,'tblCellMar')
        for side in ['top','left','bottom','right']: element(margins,side,w=108,type='dxa')
        borders=element(props,'tblBorders')
        for side in ['top','left','bottom','right','insideH','insideV']: element(borders,side,val='single',sz=4,color='000000')
        grid=element(table,'tblGrid'); element(grid,'gridCol',w=3300); element(grid,'gridCol',w=3300)
        for row in range(1 if kind=='row' else 8):
            tr=element(table,'tr')
            if kind=='span': element(element(tr,'trPr'),'trHeight',val=900,hRule='atLeast')
            for col in range(2):
                cell=element(tr,'tc'); cp=element(cell,'tcPr'); element(cp,'tcW',w=3300,type='dxa')
                element(cp,'vAlign',val=align if col==1 or kind=='span' and col==0 else 'top')
                if kind=='row': text='\n'.join(f'Long{n}' for n in range(40)) if col==0 else f'MarkerRow{align.title()}'
                elif col==0:
                    element(cp,'vMerge',val='restart' if row==0 else 'continue'); text=f'MarkerSpan{align.title()}' if row==0 else ''
                else: text=f'Right{row}'
                cell.append(paragraph(text))
        body.insert(0,table); parts['word/document.xml']=ET.tostring(root,encoding='utf-8',xml_declaration=True)
        with ZipFile(path,'w',compression=ZIP_DEFLATED) as package:
            for name,data in parts.items():
                info=ZipInfo(name,date_time=(2000,1,1,0,0,0)); info.compress_type=ZIP_DEFLATED; package.writestr(info,data)
        with ZipFile(path) as package: assert package.testzip() is None
    print('PASS four synthetic single-row/vertical-span center/bottom DOCX cases')
if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('destination',type=Path); generate(parser.parse_args().destination)
