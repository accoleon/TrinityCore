#!/usr/bin/env python3
"""Per spec and ability: damage k/s, casts/min, mean hit for each wave's pulls against the reference player(s) of
docs/reference/wcl/3421-raid-finder-twin-fangs.json; healing done k/s and overheal per healer; per pull kill time,
raid damage, deaths, raid healing.

usage: gap_table.py <reference json> <label>=<enc json>,<enc json>,... ..."""
import json, sys

SPECS = ('Druid-Restoration', 'Shaman-Restoration', 'Druid-Guardian')
ref = json.load(open(sys.argv[1]))
waves = []
for arg in sys.argv[2:]:
    label, files = arg.split('=', 1)
    waves.append((label, [json.load(open(f)) for f in files.split(',')]))

rdur = ref['duration_s']
print(f"reference {ref['report']}#{ref['fight']}: kill {rdur:.1f} s, raid damage {ref['damage_done']['per_s']/1e6:.2f} M/s")
for label, pulls in waves:
    for p in pulls:
        e = p['encounter']; dur = e['duration_s']
        dmg = sum(r['amount'] for r in p['damage']); heal = sum(r['amount'] for r in p['healing'])
        print(f"  {label} enc {e['id']}: kill {dur:.1f} s, raid damage {dmg/dur/1e6:.2f} M/s "
              f"({dmg/dur/ref['damage_done']['per_s']:.2f} of the reference), deaths {len(p['deaths'])}, raid healing {heal/dur/1e3:.0f} k/s")

for spec in SPECS:
    print(f"\n== {spec}")
    rp = [x for x in ref['players'] if x['spec'] == spec]
    for x in rp:
        a = x['active_s'] or rdur
        print(f"  reference {x['name']}: damage {x['damage_done']['per_s']/1e3:.1f} k/s, healing {x['healing_done']['per_s']/1e3:.1f} k/s")
    for label, pulls in waves:
        for p in pulls:
            dur = p['encounter']['duration_s']
            for r in p['damage']:
                if r['spec'] == spec:
                    h = next((y for y in p['healing'] if y['player'] == r['player']), None)
                    hs = f", healing {h['hps']/1e3:.1f} k/s overheal {h['overheal']:.1f}%" if h else ''
                    print(f"  {label} enc {p['encounter']['id']} {r['player']}: damage {r['dps']/1e3:.1f} k/s{hs}")
    # per ability damage: reference per player, ours per wave pooled over its players of the spec
    ids = {}
    for x in rp:
        for sid, ab in x['abilities']['damage'].items():
            ids.setdefault(int(sid), ab['name'])
    for label, pulls in waves:
        for p in pulls:
            for s in p['spells']:
                if s['spec'] == spec and s['kind'] == 'damage' and s['amount'] > 0.02 * sum(r['amount'] for r in p['damage'] if r['player'] == s['player']):
                    ids.setdefault(s['spell'], s['name'])
    print(f"  {'ability':<28}" + ''.join(f"{l:>34}" for l in ['reference'] + [w[0] for w in waves]))
    print(f"  {'':<28}" + ''.join(f"{'k/s  casts/min  mean hit':>34}" for _ in range(1 + len(waves))))
    for sid, name in sorted(ids.items()):
        cells = []
        ks = [x['abilities']['damage'].get(str(sid), {}).get('amount', 0) / rdur / 1e3 for x in rp]
        cpm = [x['cast_counts'].get(str(sid), {}).get('n', 0) / rdur * 60 for x in rp]
        per = [x['abilities']['damage'].get(str(sid), {}).get('per_cast') for x in rp]
        cells.append(' / '.join(f"{k:.1f}" for k in ks) + '  ' + ' / '.join(f"{c:.1f}" for c in cpm) + '  ' +
                     ' / '.join('-' if v is None else f"{v/1e3:.0f}k/cast" for v in per))
        for label, pulls in waves:
            k, c, hit = [], [], []
            for p in pulls:
                dur = p['encounter']['duration_s']
                for s in p['spells']:
                    if s['spec'] == spec and s['kind'] == 'damage' and s['spell'] == sid:
                        k.append(s['amount'] / dur / 1e3); c.append((s['casts'] or 0) / dur * 60); hit.append(s['avg'] / 1e3)
            k.sort(); c.sort(); hit.sort()
            med = lambda v: v[len(v) // 2] if v else 0
            cells.append(f"{med(k):.1f}  {med(c):.1f}  {med(hit):.1f}k" if k else '-')
        print(f"  {sid:>8} {name:<19}" + ''.join(f"{x:>34}" for x in cells))
