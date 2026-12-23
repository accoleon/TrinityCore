"""deaths.py PICKLES [seconds]: for every death with a living Holy Paladin: the victim's hits and heals, the paladin's casts and what stood ready (cooldown from its last cast), its external_wait rows and position."""
import sys, os, json, math, collections as C
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "../../i1903mj/readers"))
import mj, keys
NM = json.load(open(os.path.join(HERE, "names.json"))); W = float(sys.argv[2]) if len(sys.argv) > 2 else 8
CD = {31821: 150, 31884: 120, 633: 252, 6940: 120, 1022: 240, 642: 210, 498: 42, 432459: 45}
for P in mj.load(sys.argv[1]):
    if P["s"][0] == "c": continue
    o = keys.build(P); g = next(k for k, v in P["mem"].items() if v == "Holy"); ev = P["ev"]
    died = o["died"]
    for t, v in died:
        if any(w == g and x < t and not any(e[1] == g and e[2] == "death" and e[3] == "revived" and x < e[0] < t for e in ev) for x, w in died if x < t): continue
        r = []; used = {}
        for e in ev:
            if e[0] > t + .3: break
            d = e[4]
            if e[1] == g and e[2] == "rotation" and e[3] in ("cast_verified", "cast_unverified", "external_cast"): used[d.get("spell")] = e[0]
            if e[0] < t - W: continue
            dt = e[0] - t
            if e[1] == v and e[2] == "damage" and e[3] == "taken": r.append(f"  {dt:5.1f} HIT {d['source']} {d['spell']} {100*d['damage']/d['max_hp']:.0f}% abs {100*d['absorbed']/d['max_hp']:.0f}% -> {100*d['hp']/d['max_hp'] - (0 if d['hp'] else 0):.0f}%")
            if e[1] == g and e[2] == "heal" and e[3] == "done" and d.get("target_guid", "").endswith(f"{v:08X}") and d["effective"] > 2e4: r.append(f"  {dt:5.1f} heal {NM.get(str(d['spell']), d['spell'])} {d['effective']/1e3:.0f}k of {d['target_max_hp']/1e3:.0f}k -> {d['target_hp_pct']:.0f}%")
            if e[1] == g and e[2] == "heal" and e[3] == "cast": r.append(f"  {dt:5.1f} CAST {NM.get(str(d['spell']), d['spell'])} on {d['target'][:4]} now {d['now_pct']:.0f} projected {d['projected_pct']:.0f}")
            if e[1] == g and e[2] == "rotation" and e[3] in ("cast_verified", "cast_unverified", "cast_refused", "interrupt", "external_cast"): r.append(f"  {dt:5.1f}   {e[3]} {NM.get(str(d.get('spell')), d.get('spell'))} {d.get('target','')[:12]} {d.get('result', d.get('why', ''))} {d.get('line','')}")
            if e[2] == "controller" and e[3] == "external_wait" and d.get("target", "")[:4] == {x: y for y, x in mj.MEM.items()}[P["mem"][v]]: r.append(f"  {dt:5.1f} external_wait {d['why']} need {d['need']} spell {d['driver_spell']} projected {d['projected_pct']:.0f} in {d['cross_in_ms']}")
        print(f"\n{P['s']} +{P['lv']} {t:.0f} {P['mem'][v]} | ready: {[NM[str(k)] for k, c in CD.items() if t - used.get(k, -999) > c]}"); print("\n".join(r))
