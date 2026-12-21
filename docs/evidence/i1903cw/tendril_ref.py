#!/usr/bin/env python3
"""The reference party's Devastating Power 1310414 per spec from `wcl-ref events 12825 --difficulty m+ --ability 1310414 --limit 0 --json`
(Rq8vjW6TXLaMwYPA#1): stack gains (one from a Tendril proc, three from a first strike), per minute over the fight and over the
minutes holding a gain, the stacks at the first stand (31 s) +0/+15/+30, and how many three-stack gains come a whole multiple of
5 s (within 0.5 s) after the one before when 7-61 s apart.  A removebuff followed by an applybuff at the same time is the log's
oldest-stack swap, not a loss.
usage: tendril_ref.py EVENTS_JSON [STAND_S]"""
import collections, json, sys
ev = json.load(open(sys.argv[1]))['kills'][0]['events']
stand = float(sys.argv[2]) if len(sys.argv) > 2 else 31.0
dur = ev and json.load(open(sys.argv[1]))['kills'][0]['duration_s']
cur = collections.defaultdict(int); gains = collections.defaultdict(list); tl = collections.defaultdict(list)
for i, e in enumerate(ev):
    p, ty = e['source'], e['type']
    if ty == 'applybuffstack':
        gains[p].append((e['t_s'], e['stack'] - cur[p])); cur[p] = e['stack']
    elif ty == 'removebuffstack':
        cur[p] = e['stack']
    elif ty == 'removebuff':
        n = ev[i + 1] if i + 1 < len(ev) else None
        if not (n and n['type'] == 'applybuff' and n['source'] == p and abs(n['t_s'] - e['t_s']) < 0.01):
            cur[p] = 0
    elif ty == 'applybuff' and cur[p] == 0:
        cur[p] = 1; gains[p].append((e['t_s'], 1))
    tl[p].append((e['t_s'], cur[p]))
def at(p, t):
    v = 0
    for et, s in tl[p]:
        if et > t: break
        v = s
    return v
print(f'fight {dur:.0f} s, stand {stand} s')
print('player'.ljust(22) + 'singles/min triples/min gained/min gained/min(held) @+0 @+15 @+30 triples-on-5s-grid')
for p in sorted(gains):
    g = [x for x in gains[p] if x[1] > 0]
    singles = sum(1 for _, x in g if x < 3); triples = [t for t, x in g if x >= 3]
    total = sum(x for _, x in g); held = len({int(t // 60) for t, _ in g})
    iv = [b - a for a, b in zip(triples, triples[1:]) if 7 < b - a < 61]
    grid = sum(1 for x in iv if abs(x - 5 * round(x / 5)) <= 0.5)
    print(p.ljust(22) + f'{singles / dur * 60:11.1f} {len(triples) / dur * 60:11.2f} {total / dur * 60:10.1f} {total / held:16.1f} {at(p, stand):4d} {at(p, stand + 15):4d} {at(p, stand + 30):4d} {grid}/{len(iv)}')
