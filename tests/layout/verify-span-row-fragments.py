# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF extraction of a tall row inside a merged-cell group."""
from pathlib import Path
import sys
from pypdf import PdfReader
root=Path(sys.argv[1])
for name in ['tall-span.pdf','tall-span-nested.pdf']:
    reader=PdfReader(root/name)
    assert len(reader.pages)>3
    text='\n'.join(page.extract_text() for page in reader.pages)
    lines=text.splitlines()
    for n in range(50): assert lines.count(f'Tall{n} caf\u00e9')==1, (name,n)
    for n in range(20): assert lines.count(f'Shared{n} caf\u00e9')==1, (name,n)
    for token in ['BeforeTall','AfterTall','FinalTail']: assert text.count(token)==1
    for page in reader.pages: assert page.extract_text().count('TallHeader')==1
    if name=='tall-span-nested.pdf':
        for n in range(1,10): assert lines.count(f'NestedTall{n}')==1
        assert lines.count('NestedTall0')>=2
print('PASS independent tall-span PDF: canonical text once, repeated outer/child headers')
