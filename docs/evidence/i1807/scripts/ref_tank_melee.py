#!/usr/bin/env python3
"""Nek'zali's melee on the tanks in the retail reference kills, per kill and tank: swings, avoided, main-hand and
off-hand unmitigated amounts, landed (amount + absorbed) / unmitigated, and the tank melee k/s over the kill.
Input: `wcl-ref events 3470 --difficulty raid-finder --ability 1 --kills 6 --limit 0 --json`."""
import json, statistics as st, sys
d = json.load(open(sys.argv[1]))
for k in d['kills']:
    ev = [e for e in k['events'] if e.get('source', '').startswith("Nek'zali") and e['type'] == 'damage']
    total = sum(e.get('amount', 0) + e.get('absorbed', 0) for e in ev)
    print(f"{k['report']}#{k['fight']} {k['duration_s']:.1f} s: {len(ev)} swings, tank melee {total/k['duration_s']/1000:.1f} k/s")
    by = {}
    for e in ev:
        by.setdefault(e['target'], []).append(e)
    for tg, es in by.items():
        land = [e for e in es if e.get('unmitigatedAmount')]
        mh = [e['unmitigatedAmount'] for e in land if e['unmitigatedAmount'] > 300000]
        oh = [e['unmitigatedAmount'] for e in land if e['unmitigatedAmount'] <= 300000]
        frac = [(e['amount'] + e.get('absorbed', 0)) / e['unmitigatedAmount'] for e in land]
        print(f"  {tg}: {len(es)} swings, {len(es)-len(land)} avoided, MH {len(mh)} med {int(st.median(mh)) if mh else '-'}, "
              f"OH {len(oh)} med {int(st.median(oh)) if oh else '-'}, landed/unmitigated med {st.median(frac):.3f}" if frac else f"  {tg}: {len(es)} swings, none landed")
