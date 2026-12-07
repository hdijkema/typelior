# SPDX-License-Identifier: LGPL-3.0-or-later
"""Explicit pinned fixture download; never called by CMake or qualification tests."""
import argparse
import hashlib
from pathlib import Path
import urllib.request
from qualify import manifest,checked_bytes,MAX_BYTES

def fetch(path,cache):
    """Fetch only pinned upstream entries; preserve any existing mismatching cache file."""
    value=manifest(path); cache.mkdir(parents=True,exist_ok=True)
    prefix='https://raw.githubusercontent.com/LibreOffice/core/'+value['source_revision']+'/'
    for entry in [value['notice'],*value['cases']]:
        target=cache/entry['filename']
        if target.exists(): checked_bytes(cache,entry); continue
        if not entry['url'].startswith(prefix): raise ValueError('Download outside pinned upstream revision')
        with urllib.request.urlopen(entry['url'],timeout=25) as response: data=response.read(MAX_BYTES+1)
        if len(data)!=entry['size'] or hashlib.sha256(data).hexdigest()!=entry['sha256']: raise ValueError('Downloaded fixture identity mismatch')
        with target.open('xb') as output: output.write(data)
    print('PASS pinned fixtures and notice cached; no application compatibility run')

if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('manifest',type=Path); parser.add_argument('cache',type=Path)
    args=parser.parse_args(); fetch(args.manifest,args.cache)
