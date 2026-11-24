#!/usr/bin/env python3
"""Every original top-level item's text (from the line after its first line to its end, or the whole item for a
one-liner) appears exactly once across the split outputs (header included, except forward declarations)."""
import sys, collections
sys.path.insert(0, '.')
from scan import scan
src, items = scan(sys.argv[1])
L = src.split('\n')
outs = ''.join(open(f).read() for f in sys.argv[2:])
bad = 0; n = 0
for it in items:
    if it['kind'] in ('pp', 'ns_open', 'ns_close'): continue
    n += 1
    lines = L[it['start']-1:it['end']]
    key = '\n'.join(lines[1:]) if len(lines) > 2 else '\n'.join(lines)
    c = outs.count(key)
    if c != 1:
        # one-line decls may legitimately repeat (a forward declaration replaced by a header declaration)
        bad += 1
        print(f"{it['start']:6d} {it['kind']:5s} {it['name']} occurrences={c}")
print(f'{n} items checked, {bad} not exactly once')
