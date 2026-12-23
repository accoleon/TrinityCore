"""The logged +18 to +25 kills: where each member stood as Raging Squall began: yards to the boss (the enemy's own position row) and to the centre
of the party.   uv run --with click python3 ref_drop.py"""
import sys, math, statistics as st, collections
sys.path.insert(0, sys.path[0] + "/../../i1903ny/readers")
import logs
allb = collections.defaultdict(list)
for r, k, ref in logs.runs():
    p = [x for x in ref.record["pulls"] if x["boss"].startswith("Sentinel")]
    if not p: continue
    lo, hi = p[0]["fight_start_s"], p[0]["fight_end_s"]; pl = ref.players(); ac, ab = ref.master()
    try: ev = [e for e in ref.events("Casts", "Enemies", lo, hi) if e["abilityGameID"] == 1235623]; pos = ref.positions()
    except Exception as x: print(r, k, "no pages:", str(x)[:90]); continue
    begins = [ref.fs(e["timestamp"]) for e in ev if e["type"] == "begincast"] or [ref.fs(e["timestamp"]) - 3 for e in ev if e["type"] == "cast"]
    for t in begins:
        row = {}
        for i in pl:
            a = min(pos.get(f"{i}.0", []), key=lambda q: abs(q[0] - t), default=None)
            if a and abs(a[0] - t) < 1.5: row[i] = a
        tank = next((row[i] for i in row if pl[i]["role"] == "tank"), None)
        if not tank: continue
        ds = {f"{pl[i]['spec']}": round(math.hypot(a[1] - tank[1], a[2] - tank[2])) for i, a in row.items() if pl[i]["role"] != "tank"}
        for i, a in row.items():
            if pl[i]["role"] != "tank": allb["ranged" if pl[i]["spec"].split("-")[1] in ("Elemental", "Guardian-", "Balance", "Devourer", "Marksmanship") else pl[i]["role"]].append(math.hypot(a[1] - tank[1], a[2] - tank[2]))
        print(r, f"+{k} {t - lo:.0f} s tank {tank[1]:.0f},{tank[2]:.0f} yards to the tank {ds}")
for k, v in allb.items(): print(k, len(v), "median", round(st.median(v), 1), "max", round(max(v), 1), "over 15 yd", sum(x > 15 for x in v))
