#!/usr/bin/env python3
"""The wave's stage file: i1903qz-carry/set.stage (8 parties of blood with pulls 1 to 29 done, 4 of log-24953478 with pulls 1 to 32 done) under new
names, with keys of +21."""
import re, pathlib
E = pathlib.Path(__file__).resolve().parents[2]
text = (E / 'i1903qz-carry/set.stage').read_text()
names = set(re.findall(r'(?m)^bot (\S+)', text))
for name in names:
    text = re.sub(rf'\b{name}\b', name[:-3] + 'rk' + name[-1], text)
text = re.sub(r'(?m)^(\s+keystone \d+) \d+$', r'\1 21', text).replace('12 parties at +20', '12 parties at +21')
new = re.findall(r'(?m)^bot (\S+)', text)
assert len(new) == len(set(new)) == 60 and all(len(n) <= 12 for n in new) and not any(re.search(rf'\b{n}\b', text) for n in names)
(E / 'i1903rk-chain/set.stage').write_text(text)
