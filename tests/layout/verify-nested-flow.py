# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent nested-header/text conservation and direct/Poppler raster proof."""
from pathlib import Path
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader
root=Path(sys.argv[1])
reader=PdfReader(root/'nested-rows.pdf')
assert len(reader.pages)>=4
text='\n'.join(page.extract_text() for page in reader.pages)
assert text.count('Before caf\u00e9')==1 and text.count('AfterNested')==1 and text.count('Side')==1
nested_pages=0
for page in reader.pages:
    value=page.extract_text()
    assert value.count('OuterHeader')==1
    if 'InnerH0C0' in value:
        nested_pages+=1
        assert all(value.count(f'InnerH{r}C{c}')==1 for r in range(2) for c in range(2))
for row in range(2,18):
    for col in range(2): assert text.count(f'Data{row}C{col}')==1
assert nested_pages>=4
subprocess.run(['pdftoppm','-f','2','-l','2','-r','96','-png','-singlefile',str(root/'nested-rows.pdf'),str(root/'pdf-page-1')],check=True,capture_output=True)
for name in ['page-1.ppm','pdf-page-1.png']:
    image=Image.open(root/name).convert('RGB')
    assert image.getpixel((110,84))==(217,232,251)
    assert min(image.crop((5,264,475,278)).convert('L').getextrema())>=245
# Rotated exact cells wrap the identifiers; compare canonical text without layout whitespace.
complex_text=''.join(''.join(page.extract_text().split()) for page in PdfReader(root/'nested-complex.pdf').pages)
for row in range(2,18):
    for col in range(2): assert complex_text.count(f'Data{row}C{col}')==1
print('PASS independent nested PDF/raster: parent text/data once, repeated inner/outer headers, complex child sources and bounded ink')
