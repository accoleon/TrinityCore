#!/usr/bin/env python3
"""Per bot spec, the gear lines (bonus ids order-free, enchants, gems) of two stage files that differ.
usage: gear_diff.py REF.stage (stage-library from-report Rq8vjW6TXLaMwYPA --fight 1) STAGE"""
import re, sys
def blocks(p):
    out, cur = {}, None
    for l in open(p):
        m = re.match(r'bot (\S+) \S+ \S+ (\S+) (\S+)', l)
        if m: cur = m.group(2) + '-' + m.group(3); out[cur] = {}; continue
        m = re.match(r'\s+(\w+)=,?(.*)', l)
        if cur and m: out[cur][m.group(1)] = m.group(2).strip()
    return out
def norm(x):
    d = dict(kv.split('=', 1) for kv in x.split(',') if '=' in kv)
    if 'bonus_id' in d: d['bonus_id'] = '/'.join(sorted(d['bonus_id'].split('/')))
    return d
a, b = blocks(sys.argv[1]), blocks(sys.argv[2])
diffs = 0
for spec in sorted(set(a) | set(b)):
    A, B = a.get(spec, {}), b.get(spec, {})
    for s in sorted(set(A) | set(B)):
        if norm(A.get(s, '')) != norm(B.get(s, '')):
            diffs += 1; print(spec, s, '\n  ref  ', A.get(s), '\n  stage', B.get(s))
    print(f'{spec}: {len(A)} reference slots, {len(B)} stage slots')
print(f'{diffs} differing slot(s)')
