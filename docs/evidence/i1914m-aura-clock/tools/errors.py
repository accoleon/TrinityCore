#!/usr/bin/env python3
"""errors.py with1 without1 without2 with2 (set directories): error, warning-of-failure and crash lines of each set's server logs; the shapes one build has and the other lacks."""
import collections, glob, io, re, subprocess, sys
def lines(d):
    for f in sorted(glob.glob(d + '/set/*.log*')):
        if f.endswith('.zst'): yield from subprocess.run(['zstd', '-dcq', f], capture_output=True, text=True, errors='replace').stdout.splitlines()
        else: yield from open(f, errors='replace')
C = []
for d in sys.argv[1:5]:
    c = collections.Counter(); crash = 0; n = 0
    for l in lines(d):
        n += 1
        if re.search(r'ASSERTION FAILED|Segmentation|SIGSEGV|SIGABRT|crash', l, re.I): crash += 1; c['CRASH ' + l.strip()[:200]] += 1
        elif re.search(r'\b(ERROR|FATAL)\b|error|exception|assert', l):
            s = re.sub(r'^[\d\-_: .]+', '', l.strip()); s = re.sub(r"'[^']*'|\b[A-Z][a-z]+q[a-z]\b", 'X', s); s = re.sub(r'0x[0-9A-Fa-f]+|\d+', 'N', s)
            c[s[:220]] += 1
    print(f'{d}: {n} log lines, {crash} crash lines, {sum(c.values())} error lines, {len(c)} shapes, files {[x.rsplit("/",1)[1] for x in glob.glob(d + "/set/*.log*")]}')
    C.append(c)
w, b = C[0] + C[3], C[1] + C[2]
for title, x, y in (('only with the change', w, b), ('only without it', b, w)):
    only = [(k, v) for k, v in x.items() if k not in y]; print(f'\n{title}: {len(only)} shapes')
    for k, v in sorted(only, key=lambda t: -t[1])[:30]: print(f'  {v:5}  {k}')
