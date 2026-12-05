# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF and direct raster proof for a repeated two-row header."""
from pathlib import Path
import subprocess
import sys
from PIL import Image, ImageChops
from pypdf import PdfReader
root=Path(sys.argv[1])
reader=PdfReader(root/'repeated-headers.pdf')
assert len(reader.pages)==3
all_text=''
for page in reader.pages:
    text=page.extract_text()
    assert text.count('HeaderA0')==1 and text.count('HeaderB0')==1
    assert 'Data' in text
    all_text+=text+'\n'
for row in range(2,13):
    for column in range(2):
        assert all_text.count(f'Data{row}C{column}')==1
for page in range(3):
    subprocess.run(['pdftoppm','-f',str(page+1),'-l',str(page+1),'-r','96','-png','-singlefile',str(root/'repeated-headers.pdf'),str(root/f'pdf-{page}')],check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
for prefix,suffix in [('page','ppm'),('pdf','png')]:
    images=[Image.open(root/f'{prefix}-{page}.{suffix}').convert('RGB') for page in range(3)]
    header=(19,19,461,101)
    assert ImageChops.difference(images[0].crop(header),images[1].crop(header)).getbbox() is None
    assert ImageChops.difference(images[0].crop(header),images[2].crop(header)).getbbox() is None
    assert images[1].getpixel((430,45))==(217,232,251)
print('PASS independent PDF/raster: two identical searchable header rows on each page; data rows once')
kept=PdfReader(root/'kept-table.pdf')
assert len(kept.pages)==2 and 'KeptRow' not in kept.pages[0].extract_text()
for row in range(3):
    assert kept.pages[1].extract_text().count(f'KeptRow{row}')==1
flowing=PdfReader(root/'flowing-table.pdf')
assert len(flowing.pages)==3 and all('HeaderA0' in page.extract_text() for page in flowing.pages)
print('PASS fitting table moves whole; oversized kept table flows with repeated headers')
