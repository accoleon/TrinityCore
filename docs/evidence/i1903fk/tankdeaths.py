#!/usr/bin/env python3
"""The last S seconds of each tank that died before its healer in our Hoardmonger pulls: per second health, hits by source, Stagger's tick, own and the healer's
effective heals, and what the healer cast. Usage: tankdeaths.py S DB:RUNS..."""
import collections, sys
sys.path.insert(0, "../i1903ev")
import hoardlib as h
S = int(sys.argv[1])
for spec in sys.argv[2:]:
    con, runs = h.connect(spec)
    for p in h.pulls(con, runs):
        g = next((x for x, s in p["members"].items() if s == "Brew"), None); r = next((x for x, s in p["members"].items() if s == "Resto"), None)
        td = next((t for t, w, _ in p["deaths"] if w == g), None); hd = next((t for t, w, _ in p["deaths"] if w == r), 1e9)
        if td is None or hd < td or td > 100: continue
        me = {v: a for a, v in p["names"].items()}[g]; row = collections.defaultdict(lambda: dict(hp=None, hit=[], tick=0, own=0, heal=0)); end = p["start"] + td * 1000
        for ms, x, y, kd, e in h.rows(con, g, end - S * 1000, end + 300, ("Combat.damage.taken", "Combat.heal.done")):
            s = int((ms - end) // 1000)
            if kd.endswith("taken"):
                row[s]["hp"] = 100 * e["hp"] / max(1, e["max_hp"])
                if e["spell"] == 124255: row[s]["tick"] += e["damage"]
                elif e["damage"] + e["absorbed"]: row[s]["hit"].append(f"{(e['source'] or '?')[:9]}{'' if not e['spell'] else ':' + h.ability(e['spell'])[:9]} {(e['damage']+e['absorbed'])/1e3:.0f}({e['damage']/1e3:.0f}){'' if e.get('front', True) else 'behind'}{' nodef' if e.get('cast_no_defense') else ''}")
            elif e["target"] == me: row[s]["own"] += e["effective"]
        casts = []
        for ms, x, y, kd, e in h.rows(con, r, end - S * 1000, end, ("Combat.heal.done", "Combat.rotation.cast")):
            s = int((ms - end) // 1000)
            if kd.endswith("cast"): casts.append(f"{s}:{e.get('spell_name') or e.get('name') or e.get('spell')}>{(e.get('target') or '')[:8]}")
            elif e["target"] == me: row[s]["heal"] += e["effective"]
        tc = [f"{int((ms-end)//1000)}:{e.get('spell_name') or e.get('name') or e.get('spell')}" for ms, x, y, kd, e in h.rows(con, g, end - S * 1000, end, ("Combat.rotation.cast",))]
        print(f"\npull {p['id']} {p['party']} tank dead at {td:.0f} s, others dead by then {[(p['members'][w][:5], round(t)) for t, w, _ in p['deaths'] if t < td]}")
        for s in sorted(row): x = row[s]; print(f"  {s:4d} hp {x['hp'] if x['hp'] is None else round(x['hp'])}% tick {x['tick']/1e3:.0f}k own +{x['own']/1e3:.0f}k healer +{x['heal']/1e3:.0f}k | {', '.join(x['hit'])}")
        print("   healer:", " ".join(casts)); print("   tank:", " ".join(tc))
