#!/usr/bin/env python3
"""Classify the non-moved +/- lines of a --color-moved diff."""
import re, sys, collections
ANSI = re.compile(r'\x1b\[[0-9;]*m')
cats = collections.Counter(); other = []
for raw in open(sys.argv[1]).read().split('\n'):
    m = re.match(r'\x1b\[(3[12])m([+-])', raw)
    if not m or raw.startswith('\x1b[1m'): continue
    l = ANSI.sub('', raw)
    if l.startswith('+++') or l.startswith('---'): continue
    sign = l[0]; s = l[1:].strip()
    if s == '': c = 'blank'
    elif s.startswith('#include'): c = 'include'
    elif s.startswith('#ifndef') or s.startswith('#define') or s.startswith('#endif'): c = 'header guard'
    elif s.startswith('//') or s.startswith('/*') or s.startswith('*'): c = 'comment'
    elif s.startswith('using namespace'): c = 'using-directive'
    elif re.match(r'(namespace\b|\{$|\}( // namespace.*)?;?$)', s): c = 'namespace/brace'
    else: c = 'declaration/other'
    cats[sign + ' ' + c] += 1
    if c == 'declaration/other': other.append(l)
for k, v in sorted(cats.items()): print(f'{v:5d} {k}')
print('--- declaration/other lines:')
for l in other: print(l)
