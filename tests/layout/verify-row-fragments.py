# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent searchable PDF and raster checks; synthetic document only."""
from pathlib import Path
import re
import subprocess
import sys
from PIL import Image
from pypdf import PdfReader
root=Path(sys.argv[1])
reader=PdfReader(root/'row-fragments.pdf')
assert len(reader.pages)>=3
joined='\n'.join(page.extract_text() for page in reader.pages)
assert sorted(int(n) for n in re.findall(r'Line(\d+) UTF-8 café',joined))==list(range(31))
assert 'caf?' not in joined and '\ufffd' not in joined
assert joined.count('Short cell')==1 and joined.count('Tail')==1
for n,page in enumerate(reader.pages):
    assert page.extract_text().count('Header')==1
    subprocess.run(['pdftoppm','-f',str(n+1),'-l',str(n+1),'-r','96','-png','-singlefile',str(root/'row-fragments.pdf'),str(root/f'pdf-{n}')],check=True,capture_output=True)
    for name in [f'page-{n}.ppm',f'pdf-{n}.png']:
        image=Image.open(root/name).convert('RGB')
        # Whole source row continues inside the body, with ink on every page.
        assert min(image.crop((25,62,220,220)).convert('L').getextrema())<150
        assert min(image.crop((5,264,475,278)).convert('L').getextrema())>=245
print('PASS independent PDF/raster: 31 UTF-8 lines once, short-cell text once, repeated headers and bounded ink')
