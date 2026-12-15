#!/usr/bin/env python3
"""A fresh-roster wave from the composed stage file: every bot name gets SUFFIX (cut to 12 letters), the duplicated copy's
`.bots give` lines name the copy's bot (stage-library compose leaves the base name there), and the park file logs each out.
usage: wave.py COMPOSED SUFFIX OUT.stage PARK.stage"""
import sys, re
src, suf, out, park = sys.argv[1:5]
lines = open(src).read().split('\n')
cur = None
names = []
fixed = []
for l in lines:
    m = re.match(r'bot (\S+) ', l)
    if m:
        cur = m.group(1); names.append(cur)
    m = re.match(r'(\s*\.bots give )(\S+)( .*)', l)
    if m and cur and m.group(2) != cur:
        l = m.group(1) + cur + m.group(3)
    fixed.append(l)
ren = {n: (n + suf) if len(n) + len(suf) <= 12 else n[:11 - len(suf)] + n[-1] + suf for n in names}
assert len(set(ren.values())) == len(ren), 'name clash'
rx = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, ren), key=len, reverse=True)) + r')\b')
text = '\n'.join(rx.sub(lambda m: ren[m.group(1)], l) if not l.startswith('#') else l for l in fixed)
open(out, 'w').write(text)
open(park, 'w').write(''.join('.bots logout %s\n' % ren[n] for n in names))
print(len(names), 'bots;', sum(1 for l in text.split('\n') if '.bots give' in l), 'give lines')
