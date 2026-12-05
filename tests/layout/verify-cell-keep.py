# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent PDF ordering and text conservation for cell paragraph links."""
from pathlib import Path
import sys
from pypdf import PdfReader
root=Path(sys.argv[1])
def pages(name):
    return [page.extract_text() for page in PdfReader(root/(name+'.pdf')).pages]
linked=pages('linked')
unlinked=pages('unlinked')
assert 'HeadingA' not in linked[0] and 'HeadingA' in linked[1]
assert 'FollowA0' in linked[1] and 'FollowA1' in linked[1]
assert 'HeadingA' in unlinked[0] and 'FollowA0' not in unlinked[0]
for group in [linked,unlinked]:
    text='\n'.join(group)
    assert text.count('HeadingA')==1
    for n in range(5): assert text.count('Lead'+str(n))==1
    for n in range(3): assert text.count('FollowA'+str(n))==1
    for n in range(10): assert text.count('Tail'+str(n))==1
reserved=pages('header-reservation')
assert 'Header' not in reserved[0] and 'HeadingB' in reserved[1] and 'FollowB0' in reserved[1]
chain=pages('chain')
assert all(word in chain[1] for word in ['ChainA','ChainB','ChainC0','ChainC1'])
tail=pages('tail')
assert any(all(word in page for word in ['Long12','Long13','Following0','Following1']) for page in tail)
spacing=pages('spacing')
assert any('HeadingS' in page and 'FollowS0' in page for page in spacing)
conflict=pages('conflict')
assert all('Kept'+str(n) in conflict[0] for n in range(7)) and 'Next0' not in conflict[0]
assert 'Next0' in conflict[1] and 'Next1' in conflict[1]
print('PASS independent searchable PDF: linked cell starts/chains/tails, header reservation and preserved keep-lines')
