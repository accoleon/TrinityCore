"""throws.py CODE...: The Hoardmonger's 1234734 / 1234233 / 1234738-1234750 cast events in each Spoiled Supplies: targets by time, beside the hits."""
import sys, collections
sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
for x in sys.argv[1:]:
    r = ref(x); act, ab = r.master(); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]
    sp = lambda g: pl[g]["spec"].split("-")[-1] if g in pl else str((act.get(g) or {}).get("name", g)) if isinstance(act, dict) else str(g)
    try: ca = [dict(e, s=r.fs(e["timestamp"]) - lo) for e in r.events("Casts", "Enemies", lo, hi, check=False)]
    except BaseException as q: print(x, "no enemy casts", type(q), str(q)[:200]); continue
    n = collections.Counter((e["abilityGameID"], e["type"]) for e in ca); print(f"+{RUNS[x]}", {k: v for k, v in n.items() if 1234000 < k[0] < 1236000 or 1245000 < k[0] < 1246000})
    th = [e for e in ca if e["abilityGameID"] == 1234734 and e["type"] == "cast"]; last = -99
    for e in th:
        if e["s"] - last > 15: print("   wave", round(e["s"], 1), end=": ")
        last = e["s"]; print(round(e["s"] % 100, 1), sp(e.get("targetID")), end="; ")
    print()
