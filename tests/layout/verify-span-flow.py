# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent searchable text conservation and bounded span-frame raster proof."""
from pathlib import Path
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader
root=Path(sys.argv[1])
for name in ['span-flow.pdf','span-nested.pdf']:
    reader=PdfReader(root/name)
    assert len(reader.pages)>=3
    text='\n'.join(page.extract_text() for page in reader.pages)
    for row in range(17): assert text.count(f'Span{row} caf\u00e9')==1
    for row in range(8): assert text.count(f'Peer{row} caf\u00e9')==1
    for row in range(1,9): assert text.count(f'Row{row}')==1
    assert text.count('SpanTail')==1
    for page in reader.pages: assert page.extract_text().count('SpanHeader')==1
    if name=='span-nested.pdf':
        for row in range(1,6): assert text.count(f'NestedSpan{row}')==1
subprocess.run(['pdftoppm','-f','2','-l','2','-r','96','-png','-singlefile',str(root/'span-flow.pdf'),str(root/'pdf-page-1')],check=True,capture_output=True)
for name in ['page-1.ppm','pdf-page-1.png']:
    image=Image.open(root/name).convert('RGB')
    assert image.crop((5,264,475,278)).convert('L').getextrema()[0]>=245
print('PASS independent spanning-cell text conservation, repeated headers and bounded page raster')
