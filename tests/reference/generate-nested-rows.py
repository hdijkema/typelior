# SPDX-License-Identifier: LGPL-3.0-or-later
"""Deterministic nested tall-row probes, not a production DOCX exporter."""
import argparse
import json
from pathlib import Path
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'

def generate(destination):
    """Use explicit widths, margins and repeat prefixes at two/three table levels."""
    destination.mkdir(parents=True,exist_ok=True)
    cases=[{'id':name,'depth':depth,'paragraphs':[],
            'page':{'width':14400 if depth==3 else 7200,'height':4200,'margin':300}}
           for name,depth in [('nested-tall',2),('deep-tall',3)]]
    case_file=destination/'cases.json'
    case_file.write_text(json.dumps(cases,indent=2)+'\n',encoding='utf-8')
    base=runpy.run_path(str(Path(__file__).with_name('generate.py')))
    base['generate'](destination,case_file)
    def element(parent,name,**attrs):
        return ET.SubElement(parent,f'{{{W}}}{name}',{f'{{{W}}}{key}':str(value) for key,value in attrs.items()})
    def paragraph(text):
        document=ET.fromstring(base['document']({'paragraphs':[{'text':text,'widow_control':False}]}))
        return document.find(f'{{{W}}}body/{{{W}}}p')
    def table(level,depth,width):
        result=ET.Element(f'{{{W}}}tbl'); props=element(result,'tblPr')
        element(props,'tblW',w=width,type='dxa'); element(props,'tblLayout',type='fixed')
        margins=element(props,'tblCellMar')
        for side,value in [('top',80),('right',100),('bottom',100),('left',80)]: element(margins,side,w=value,type='dxa')
        borders=element(props,'tblBorders')
        for side in ['top','left','bottom','right','insideH','insideV']: element(borders,side,val='single',sz=4,color='000000')
        grid=element(result,'tblGrid')
        for column in range(2): element(grid,'gridCol',w=width//2)
        for row in range(2):
            tr=element(result,'tr'); rp=element(tr,'trPr')
            if row==0: element(rp,'tblHeader'); element(rp,'trHeight',val=600,hRule='exact')
            for column in range(2):
                cell=element(tr,'tc'); cp=element(cell,'tcPr'); element(cp,'tcW',w=width//2,type='dxa')
                text=f'Header{level}' if row==0 and column==0 else ''
                if row==1 and column==0 and level+1==depth:
                    text='\n'.join([f'Line{line} caf\u00e9' for line in range(100,160)]+['FinalText'])
                cell.append(paragraph(text))
                if row==1 and column==0 and level+1<depth:
                    cell.append(table(level+1,depth,width//2-180)); cell.append(paragraph(''))
        return result
    for case in cases:
        path=destination/(case['id']+'.docx')
        with ZipFile(path) as package: parts={name:package.read(name) for name in package.namelist()}
        document=ET.fromstring(parts['word/document.xml']); body=document.find(f'{{{W}}}body')
        body.insert(0,table(0,case['depth'],case['page']['width']-600)); body.insert(1,paragraph(''))
        parts['word/document.xml']=ET.tostring(document,encoding='utf-8',xml_declaration=True)
        with ZipFile(path,'w',compression=ZIP_DEFLATED) as package:
            for name,data in parts.items():
                info=ZipInfo(name,date_time=(2000,1,1,0,0,0)); info.compress_type=ZIP_DEFLATED; package.writestr(info,data)
    print('PASS two deterministic nested tall-row Word probes')

if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('destination',type=Path); generate(parser.parse_args().destination)
