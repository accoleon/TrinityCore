#!/usr/bin/env python3
"""Per ability hit sizes from the cached per-player DamageDone tables of wclspec.py: for every cached table whose entries hold
the named ability, its uses, hits, crit%, average normal hit, average crit and damage per use. Usage: wclhits.py RAWDIR NAME..."""
import glob, json, statistics, sys
raw, want = sys.argv[1], sys.argv[2:]
for path in glob.glob(raw + '/*.json'):
    try: rep = json.load(open(path))['data']['reportData']['report']
    except Exception: continue
    if not isinstance(rep, dict) or 'dd' not in rep: continue
    ents = rep['dd']['data']['entries']
    src = (ents[0].get('sources') or [{}])[0].get('icon', '?') if ents else '?'
    for e in ents:
        if e['name'] not in want: continue
        hd = {h['type']: h for h in e.get('hitdetails', [])}
        n = hd.get('Hit', {}); c = hd.get('Critical Hit', {})
        avg = lambda h: h['total'] / h['count'] if h.get('count') else 0
        print(f"{src:<22} {e['name']:<20} {e['guid']:>8} uses {e.get('uses', 0):>4} hits {e.get('hitCount', 0):>4} ticks {e.get('tickCount', 0):>4} "
              f"crit {100 * e.get('critHitCount', 0) / max(1, e.get('hitCount', 0)):3.0f}% hit {avg(n):8.0f} crit {avg(c):8.0f} "
              f"per use {e['total'] / max(1, e.get('uses', 0) or e.get('hitCount', 1)):9.0f}")
