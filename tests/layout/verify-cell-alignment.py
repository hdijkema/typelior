# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent aligned text/raster proof plus reviewed Word behavior oracle."""
from pathlib import Path
import hashlib
import json
import re
import runpy
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader
root=Path(sys.argv[1]); reference=Path(__file__).resolve().parents[1]/'reference'
baseline=json.loads((reference/'baselines/word-cell-alignment-16.0.20625.json').read_text(encoding='utf-8'))
assert baseline['complete'] and len(baseline['cases'])==4
regenerated=root/'reference-inputs'; runpy.run_path(str(reference/'generate-cell-alignment.py'))['generate'](regenerated)
for case in baseline['cases']:
    assert hashlib.sha256((regenerated/(case['case']+'.docx')).read_bytes()).hexdigest()==case['input_sha256']
    assert case['resaved_text_preserved'] and len(case['markers'])==1 and case['markers'][0]['page']==0
for kind in ['row','span']:
    center=next(case for case in baseline['cases'] if case['case']==f'alignment-{kind}-center')
    bottom=next(case for case in baseline['cases'] if case['case']==f'alignment-{kind}-bottom')
    assert center['markers'][0]['y']>bottom['markers'][0]['y']+40
    for align in ['center','bottom']:
        name=f'{kind}-{align}'; reader=PdfReader(root/(name+'.pdf')); text='\n'.join(page.extract_text() for page in reader.pages)
        assert len(reader.pages)>1 and text.count('Marker-'+name)==1
        assert 'Marker-'+name in reader.pages[0].extract_text()
        if kind=='row':
            for row in range(40): assert re.findall(r'\bLong\d+\b',text).count(f'Long{row}')==1
            nested='\n'.join(page.extract_text() for page in PdfReader(root/(name+'-nested.pdf')).pages)
            for row in range(1,18): assert nested.split().count(f'Nested{row}')==1
        else:
            for row in range(8): assert text.count(f'Right{row}')==1
# Compare a marker-only interior column, excluding all grid/page boundaries.
def ink_bounds(path,kind):
    image=Image.open(path).convert('L'); box=(248,25,440,255) if kind=='row' else (28,25,232,255)
    mask=image.crop(box).point(lambda value:255 if value<100 else 0); bounds=mask.getbbox(); assert bounds
    return bounds[1]+box[1],bounds[3]+box[1]
for kind,align in [('row','bottom'),('span','center')]:
    name=f'{kind}-{align}'; subprocess.run(['pdftoppm','-f','1','-l','1','-r','96','-png','-singlefile',str(root/(name+'.pdf')),str(root/(name+'-pdf'))],check=True,capture_output=True)
    direct=ink_bounds(root/(name+'.ppm'),kind); independent=ink_bounds(root/(name+'-pdf.png'),kind)
    assert max(abs(a-b) for a,b in zip(direct,independent))<=3
    assert direct[0]>220 if align=='bottom' else 110<direct[0]<160
print('PASS independent center/bottom PDF/raster, canonical text once, nested data and Word fragment-alignment observations')
