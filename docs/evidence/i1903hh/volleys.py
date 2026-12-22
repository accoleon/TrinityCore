"""volleys.py CODE...: every Spoiled Supplies cast of the cached retail kills by volley: members hit, who is missing from a volley under three, hit types, who is dead."""
import sys, collections
sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
for x in sys.argv[1:]:
    r = ref(x); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]
    sp = lambda g: pl[g]["spec"].split("-")[-1] if g in pl else str(g)
    ev = [dict(e, s=r.fs(e["timestamp"]) - lo) for e in r.events("DamageTaken", "Friendlies", lo, hi, check=False) if e.get("abilityGameID") == 1234734]
    try: dead = [(r.fs(e["timestamp"]) - lo, sp(e.get("targetID"))) for e in r.events("Deaths", "Friendlies", lo, hi, check=False)]
    except BaseException: dead = "not cached"
    V = []
    for e in ev:
        if not V or e["s"] - V[-1][0]["s"] > 1.0: V.append([])
        V[-1].append(e)
    C = []
    for v in V:
        if not C or v[0]["s"] - C[-1][0][0]["s"] > 15: C.append([])
        C[-1].append(v)
    print(f"+{RUNS[x]} {hi-lo:.0f} s, deaths {dead}")
    for c in C:
        print("  ", round(c[0][0]["s"], 1), "volleys", [len(v) for v in c], "starts", [round(v[0]["s"] - c[0][0]["s"], 1) for v in c], "| short:", [(i + 1, [sp(e["targetID"]) for e in v]) for i, v in enumerate(c) if len(v) != 3], "hitTypes", dict(collections.Counter(e.get("hitType") for v in c for e in v)), "members", dict(collections.Counter(sp(e["targetID"]) for v in c for e in v)))
