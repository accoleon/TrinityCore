#!/usr/bin/env python3
"""Symbiotic Blooms 439530 applications per minute and per Wild Growth / Regrowth / Efflorescence heal event of each
Restoration Druid of a reference kill, plus Tranquility casts, channel length and heal hits.
usage: refblooms.py EVENTS.json   (wcl-ref events 3470 --ability 439530,48438,8936,81269,740,157982 --json --limit 0)"""
import json, sys
from collections import Counter, defaultdict
d = json.load(open(sys.argv[1]))
for k in d['kills']:
    dur = k['duration_s'] / 60
    ev = k['events']
    c = defaultdict(Counter)
    tranq = defaultdict(list)
    for e in ev:
        src = e['source']
        if not src.startswith('Druid-Restoration'):
            continue
        c[src][(e['ability'], e['type'])] += 1
        if e['ability'] in (740, 157982):
            tranq[src].append((e['t_s'], e['type'], e['ability']))
    print(f"{k['report']}#{k['fight']} {k['duration_s']:.1f} s")
    for src, cc in sorted(c.items()):
        blooms = cc[(439530, 'applybuff')] + cc[(439530, 'applybuffstack')] + cc[(439530, 'refreshbuff')]
        heals = {a: cc[(a, 'heal')] for a in (48438, 8936, 81269)}
        nheal = sum(heals.values())
        print(f"  {src}: Symbiotic Blooms apply {cc[(439530,'applybuff')]} stack {cc[(439530,'applybuffstack')]} refresh {cc[(439530,'refreshbuff')]}"
              f" = {blooms} ({blooms/dur:.1f}/min); bloom ticks {cc[(439530,'heal')]}; source heals WG {heals[48438]} RG {heals[8936]} Eff {heals[81269]}"
              f" -> {blooms/max(nheal,1):.4f} blooms per heal")
        if tranq[src]:
            casts = [t for t, ty, a in tranq[src] if ty == 'cast' and a == 740]
            for t0 in casts:
                hits = [t for t, ty, a in tranq[src] if ty == 'heal' and a == 157982 and t0 <= t <= t0 + 12]
                last = max(hits) if hits else t0
                print(f"    Tranquility cast at {t0:.1f} s: 157982 heal hits {len(hits)} within 12 s, last at +{last-t0:.1f} s")

# Attribution: a bloom (applybuff / applybuffstack) is credited to the source heal (Wild Growth, Regrowth, Efflorescence) of the same
# druid on the same target within 0.15 s of it; a bloom with no such heal is "other" (Implant on a cast, Twin Sprouts).
print('\nper-source chance (blooms credited to a heal / heal events of that spell)')
for k in d['kills']:
    ev = sorted(k['events'], key=lambda e: e['t_s'])
    heals = defaultdict(list)
    for e in ev:
        if e['type'] == 'heal' and e['ability'] in (48438, 8936, 81269):
            heals[(e['source'], e['target'])].append((e['t_s'], e['ability']))
    per = defaultdict(Counter)
    nheal = defaultdict(Counter)
    for (src, tgt), hs in heals.items():
        for t, a in hs:
            nheal[src][a] += 1
    for e in ev:
        if e['ability'] != 439530 or e['type'] not in ('applybuff', 'applybuffstack') or not e['source'].startswith('Druid-Restoration'):
            continue
        cand = [a for t, a in heals.get((e['source'], e['target']), []) if abs(t - e['t_s']) <= 0.15]
        if not cand and any(c['source'] == e['source'] and c['type'] == 'cast' and c['ability'] in (48438, 18562) and abs(c['t_s'] - e['t_s']) <= 0.3 for c in ev):
            cand = ['cast']
        per[e['source']][cand[-1] if cand else 'other'] += 1
    for src in sorted(per):
        p, n = per[src], nheal[src]
        print(f"  {k['report']}#{k['fight']} {src}: " + ', '.join(f"{nm} {p[a]}/{n[a]} = {p[a]/max(n[a],1):.4f}" for a, nm in ((48438, 'WG'), (8936, 'RG'), (81269, 'Eff')))
              + f", at a Wild Growth/Swiftmend cast {p['cast']}, other {p['other']}")
