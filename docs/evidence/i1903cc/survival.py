#!/usr/bin/env python3
"""Per gather (chain 12, chain 21): parties that reached the stand, the tank alive at the stand and 15/30 s after it, the
party's next wipe after the stand; parties whose tank died in the gather before any stand.

Also, for the first gather: the tank's health at the stand (the chain's `stand` row), its median and the share of parties
whose tank dies in the gather, and the stand tagger's spec per party.

Usage: survival.py OURS.json   (ours_extract.py output)"""
import json, statistics, sys

ours = json.load(open(sys.argv[1]))
for chain in (12, 21):
    rows, gather_deaths = [], []
    for p in ours:
        b, st = p["anchors"].get(f"begin{chain}"), p["anchors"].get(f"stand{chain}")
        deaths = p["players"]["Brewmaster"]["deaths"]
        if b is None:
            continue
        if st is None:
            d = [x for x in deaths if x > b]
            gather_deaths.append(f"{p['suffix']} tank died +{d[0] - b:.0f} s after begin" if d else f"{p['suffix']} no stand")
            continue
        d = [x for x in deaths if x >= st - 0.5]
        w = [x for x in p.get("wipes", []) if x >= st]
        rows.append((p["suffix"], d[0] - st if d else None, w[0] - st if w else None))
    print(f"=== chain {chain}: {len(rows)} stands")
    for s, d, w in rows:
        print(f"  {s}: tank death {'+%.1f s' % d if d is not None else 'none'} after the stand, next wipe {'+%.1f s' % w if w is not None else 'none'}")
    alive15 = sum(1 for _, d, _ in rows if d is None or d > 15)
    alive30 = sum(1 for _, d, _ in rows if d is None or d > 30)
    print(f"  tank alive at +15 s {alive15}/{len(rows)}, at +30 s {alive30}/{len(rows)}; no stand: {gather_deaths}")

SPEC_OF = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
hp, died, tagger = [], 0, {}
for p in ours:
    if p["anchors"].get("begin12") is None:
        continue
    st = p["anchors"].get("stand12")
    for _, _, d in p["chain"]:
        if d.get("chain") == 12 and d.get("result") == "stand_plan" and d.get("tagger"):
            name = next((v for k, v in SPEC_OF.items() if d["tagger"].startswith(k)), d["tagger"])
            tagger[name] = tagger.get(name, 0) + 1
            p["_tagger"] = name
        if d.get("chain") == 12 and d.get("result") == "stand" and "tank_hp_pct" in d and st is not None and "_hp" not in p:
            p["_hp"] = d["tank_hp_pct"]
    if st is None:
        died += any(x > p["anchors"]["begin12"] for x in p["players"]["Brewmaster"]["deaths"])
    elif "_hp" in p:
        hp.append(p["_hp"])
n = sum(1 for p in ours if p["anchors"].get("begin12") is not None)
print(f"=== first gather: {n} parties, tank dies in the gather {died}/{n}; tank health at the stand median "
      f"{statistics.median(hp):.0f}% (n {len(hp)}, {', '.join(f'{x:.0f}' for x in sorted(hp))}); tagger {tagger}")
for p in ours:
    if p["anchors"].get("begin12") is not None:
        print(f"  {p['suffix']}: tagger {p.get('_tagger', '-')}, stand {'%.0f%%' % p['_hp'] if '_hp' in p else 'none (tank died)' if p['anchors'].get('stand12') is None else '?'}")
