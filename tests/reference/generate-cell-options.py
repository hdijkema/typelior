# SPDX-License-Identifier: LGPL-3.0-or-later
"""Deterministic synthetic DOCX probes; these are not an application DOCX writer."""
import argparse
import json
from pathlib import Path
import runpy
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'
LONG='Cell source caf\u00e9 with several words that need more width'

def generate(destination):
    """Use explicit table widths/margins and paired fit/no-wrap source cases."""
    destination.mkdir(parents=True,exist_ok=True)
    cases=[]
    for stem,text,flags in [
        ('wrap-long',LONG,{}),('nowrap-long',LONG,{'nowrap':True}),
        ('fit-long',LONG,{'fit':True}),('plain-short','Short',{}),
        ('fit-short','Short',{'fit':True}),('fit-break',LONG+'\nShort',{'fit':True}),
        ('margin-inherited','Margin',{}),('margin-explicit','Margin',{'explicit':True})]:
        cases.append({'id':stem,'paragraphs':[{'text':text}], 'page':{'width':7200,'height':10000,'margin':300},**flags})
    case_file=destination/'cases.json'; case_file.write_text(json.dumps(cases,ensure_ascii=True,indent=2)+'\n',encoding='utf-8')
    base=runpy.run_path(str(Path(__file__).with_name('generate.py'))); base['generate'](destination,case_file)
    def element(parent,name,**attrs):
        return ET.SubElement(parent,f'{{{W}}}{name}',{f'{{{W}}}{key}':str(value) for key,value in attrs.items()})
    for case in cases:
        path=destination/(case['id']+'.docx')
        with ZipFile(path) as package: parts={name:package.read(name) for name in package.namelist()}
        root=ET.fromstring(parts['word/document.xml']); body=root.find(f'{{{W}}}body')
        table=ET.Element(f'{{{W}}}tbl'); props=element(table,'tblPr')
        element(props,'tblW',w=1800,type='dxa'); element(props,'tblLayout',type='fixed')
        margins=element(props,'tblCellMar')
        for side,value in [('top',200),('right',260),('bottom',300),('left',180)]: element(margins,side,w=value,type='dxa')
        borders=element(props,'tblBorders')
        for side in ['top','left','bottom','right','insideH','insideV']: element(borders,side,val='single',sz=4,color='000000')
        element(element(table,'tblGrid'),'gridCol',w=1800)
        cell=element(element(table,'tr'),'tc'); cp=element(cell,'tcPr'); element(cp,'tcW',w=1800,type='dxa')
        if case.get('nowrap'): element(cp,'noWrap',val=1)
        if case.get('explicit'):
            margins=element(cp,'tcMar')
            for side in ['top','right','bottom','left']: element(margins,side,w=400,type='dxa')
        if case.get('fit'): element(cp,'tcFitText',val=1)
        paragraph=base['document']({'paragraphs':[{'text':case['paragraphs'][0]['text'],'line_spacing':264,'widow_control':False}]})
        cell.append(ET.fromstring(paragraph).find(f'{{{W}}}body/{{{W}}}p'))
        for paragraph in list(body.findall(f'{{{W}}}p')): body.remove(paragraph)
        body.insert(0,table); body.insert(1,ET.Element(f'{{{W}}}p')); parts['word/document.xml']=ET.tostring(root,encoding='utf-8',xml_declaration=True)
        with ZipFile(path,'w',compression=ZIP_DEFLATED) as package:
            for name,data in parts.items():
                info=ZipInfo(name,date_time=(2000,1,1,0,0,0)); info.compress_type=ZIP_DEFLATED; package.writestr(info,data)
        with ZipFile(path) as package: assert package.testzip() is None
    print('PASS eight deterministic Word cell-option input probes')
if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('destination',type=Path); generate(parser.parse_args().destination)
