# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF text conservation and bounded raster ink for nested tall rows."""
from pathlib import Path
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader

root=Path(sys.argv[1])
for profile,depth in [(0,2),(1,3),(2,2),(3,2)]:
    reader=PdfReader(root/f'nested-tall-{profile}.pdf')
    assert len(reader.pages)>3
    texts=[''.join(page.extract_text().split()) for page in reader.pages]
    joined=''.join(texts)
    for line in range(100,160):
        assert joined.count(f'Line{line}caf\u00e9')==1, (profile,line)
    assert joined.count('FinalText')==1
    for text in texts:
        if 'Line' in text or 'FinalText' in text:
            assert all(text.count(f'Header{level}')==1 for level in range(depth)), (profile,text)
subprocess.run(['pdftoppm','-f','2','-l','2','-r','96','-png','-singlefile',
                str(root/'nested-tall-0.pdf'),str(root/'pdf-page-1')],check=True,capture_output=True,timeout=15)
for name in ['page-1.ppm','pdf-page-1.png']:
    image=Image.open(root/name).convert('RGB')
    assert image.size==(480,280)
    assert image.crop((5,265,475,278)).convert('L').getextrema()[0]>=245
    assert image.crop((20,30,240,240)).convert('L').getextrema()[0]<100
print('PASS independent nested tall-row PDF: UTF-8 once, headers at every level, bounded native/Poppler ink')
