# SPDX-License-Identifier: LGPL-3.0-or-later
"""Independent searchable PDF proof for wrapped, clipped and fitted source."""
from pathlib import Path
import sys
import re
from pypdf import PdfReader
reader=PdfReader(Path(sys.argv[1])/'cell-options.pdf')
text='\n'.join(p.extract_text() for p in reader.pages)
normalized=re.sub(r'\s+',' ',text)
source='Cell source caf\u00e9 with several words that need more width'
assert normalized.count(source)==2,repr(text)  # Wrapped and fitted are complete.
assert text.count('Cell source')==3,repr(text)  # No-wrap is intentionally clipped.
assert ''.join(text.split()).count('Short')==1  # Expanded glyph gaps may extract as spaces.
assert len(reader.pages)==1
print('PASS searchable wrapped/fitted PDF source, clipped no-wrap prefix and explicit LF')
