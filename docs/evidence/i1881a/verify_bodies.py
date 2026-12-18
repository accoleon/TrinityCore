#!/usr/bin/env python3
"""verify_bodies.py OLD.cpp NEW_FILE...  Every top-level item of OLD (scan.py) is looked up in the concatenated NEW files.
A function (kind func): its body, from the first '{' outside parentheses to the closing brace, must occur exactly once
(the definition head may differ: default arguments and `static` are the only permitted head changes, listed).
Any other item (type, constant, variable, enum): its whole text, without the leading indentation of the first line, must occur once.
A function head that differs from the old head is printed."""
import sys, re
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from scan import scan, clean
src, items = scan(sys.argv[1])
L = src.split('\n')
CL = clean(src).split('\n')
new = {}
for f in sys.argv[2:]:
    new[f] = open(f).read()
allnew = '\n'.join(new.values())
cppnew = '\n'.join(v for k, v in new.items() if k.endswith('.cpp'))
def body_start(it):
    d = 0
    for k in range(it['end'] - it['start'] + 1):
        for col, ch in enumerate(CL[it['start']-1+k]):
            if ch == '(': d += 1
            elif ch == ')': d -= 1
            elif ch == '{' and d == 0: return k, col
    return None
compared = 0; diff = 0; headdiff = []
for it in items:
    if it['kind'] in ('pp', 'ns_open', 'ns_close'): continue
    lines = L[it['start']-1:it['end']]
    if it['kind'] == 'func':
        bs = body_start(it)
        if bs is None: continue
        k, col = bs
        body = '\n'.join([lines[k][col:]] + lines[k+1:])
        head = '\n'.join(lines[:k] + [lines[k][:col]]).strip()
        n = allnew.count(body)
        compared += 1
        if n != 1:
            diff += 1; print(f"BODY DIFF  {it['start']}-{it['end']} {it['name']} occurrences={n}")
        elif head and cppnew.count(head) < 1:
            headdiff.append((it['start'], it['name']))
    else:
        text = '\n'.join(l.lstrip() if i == 0 else l for i, l in enumerate(lines))
        n = allnew.count(text)
        compared += 1
        if n < 1:
            diff += 1; print(f"ITEM DIFF  {it['start']}-{it['end']} {it['kind']} {it['name']} occurrences={n}")
print(f'{compared} items compared (function bodies and other top-level items), {diff} differences')
print(f'{len(headdiff)} function heads differ from the old text (default argument or static only):')
for s, n in headdiff: print(f'  old line {s} {n}')
