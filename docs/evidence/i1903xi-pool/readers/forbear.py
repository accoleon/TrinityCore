"""forbear.py RUN...: in each stored log every Forbearance 25771 put on or taken off a player, with the paladin cast before it, and every 633/642/1022/6940 cast that came while it stood on its target"""
import sys, os
sys.argv, args = sys.argv[:1], sys.argv[1:]
exec(open(os.path.join(os.path.dirname(__file__), "lifelog.py")).read().split("LOH =")[0])
for run in args:
    try: ref = C.resolve_ref(run, CACHE)
    except C.Fail as e: print(run, e); continue
    pl = ref.players(); T = lambda e: ref.fs(e["timestamp"])
    casts = [e for e in ref.events("Casts", check=False) if e.get("abilityGameID") in (633, 471195, 642, 1022, 204018) and e["type"] == "cast"]
    try: deb = [e for e in ref.events("Debuffs", check=False) if e.get("abilityGameID") == 25771]
    except Exception as e: deb = []; print(run, "debuffs", e)
    up = {}
    for e in deb:
        k = e["targetID"]
        if e["type"].startswith("apply"): up.setdefault(k, []).append([T(e), None])
        elif e["type"].startswith("remove") and up.get(k): up[k][-1][1] = T(e)
    print(run, "Forbearance spans", {pl.get(k, {}).get("spec", k): [(round(a, 1), b and round(b - a, 1)) for a, b in v] for k, v in up.items()})
    for e in casts:
        tgt = e.get("targetID"); tgt = e["sourceID"] if e["abilityGameID"] == 642 else tgt
        for a, b in up.get(tgt, []):
            if a + .1 < T(e) < (b or a + 30): print("   cast under it", e["abilityGameID"], round(T(e), 1), "on", pl.get(tgt, {}).get("spec", tgt), "since", round(T(e) - a, 1))
