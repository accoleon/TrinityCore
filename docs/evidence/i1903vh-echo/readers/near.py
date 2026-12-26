"""Deaths and falls below 35 % of health at Nalorakk in unpacked archives, with what took the health in the 6 s before: near.py DIR... ; logs: near.py --logs logs.pkl"""
import sys, sqlite3, collections as C, json, bisect, re, statistics as S
SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elem", 261: "Subt"}
N = {1242887: "Echoing Maul", 1255577: "Spectral Slash", 1297793: "Onslaught", 1297797: "Forceful Slam", 1262253: "Demoralizing Scream", 1243408: "Echoing Fury", 1255385: "Forceful Roar", 0: "melee", 1: "melee"}
def episodes(rows, gap=8000):
    out = []
    for t, h in rows:
        if out and t - out[-1][1] <= gap: out[-1][1] = t; out[-1][2] = min(out[-1][2], h)
        else: out.append([t, t, h])
    return out
agg = C.Counter(); dead = C.Counter(); fights = 0; secs = 0; deaths = []
def note(lab, z, t, who, hits, low, died):
    by = C.Counter()
    for s, a in hits: by[N.get(s, str(s))] += a
    top = by.most_common(1)[0][0] if by else "?"
    (dead if died else agg)[top] += 1
    if died: deaths.append("%s %.1f s %s: %s" % (lab, (t - z) / 1000, who, ", ".join("%s %.2f M" % (k, v / 1e6) for k, v in by.most_common(3))))
if sys.argv[1] == "--logs":
    import pickle
    for rid, r in sorted(pickle.load(open(sys.argv[2], "rb")).items(), key=lambda q: q[1]["lv"]):
        ev, pl = r["ev"], r["pl"]
        if r["lv"] < 18: continue
        m = sorted({e["timestamp"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860})
        if not m: continue
        st = m[-1]
        for t in reversed(m):
            if st - t > 90000: break
            st = t
        z = st - 9000; end = max(e["timestamp"] for e in ev["Casts", "Friendlies"]); fights += 1; secs += (end - z) / 1000
        hit = C.defaultdict(list); low = C.defaultdict(list)
        for e in ev["DamageTaken", "Friendlies"]:
            if e["timestamp"] < z or e.get("targetID") not in pl: continue
            hit[e["targetID"]].append((e["timestamp"], e["abilityGameID"], e.get("amount", 0) + (e.get("absorbed") or 0)))
            if e.get("maxHitPoints") and e.get("resourceActor") == 2 and 0 < e["hitPoints"] < .35 * e["maxHitPoints"]: low[e["targetID"]].append((e["timestamp"], e["hitPoints"] / e["maxHitPoints"]))
        D = [(e["targetID"], e["timestamp"]) for e in ev["Deaths", "Friendlies"] if e.get("targetID") in pl and e["timestamp"] > z]
        for g, t in D: note(rid, z, t, pl[g][2], [(s, a) for q, s, a in hit[g] if t - 6000 <= q <= t], 0, True)
        for g, v in low.items():
            for a, b, h in episodes(v):
                if not any(w == g and a - 3000 <= t <= b + 8000 for w, t in D): note(rid, z, a, pl[g][2], [(s, x) for q, s, x in hit[g] if a - 6000 <= q <= a], h, False)
else:
    for d in sys.argv[1:]:
        c = sqlite3.connect(f"file:{d}/set.sqlite?mode=ro", uri=True)
        for run, inst, op, en, res in c.execute("select run_id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=3209").fetchall():
            fights += 1; secs += (en - op) / 1000
            k = c.execute("select id from keystone_run where run_id=? and instance_id=?", (run, inst)).fetchone()[0]
            for g, nm, sp in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (k,)).fetchall():
                hit = c.execute("select t,spell,health_removed+absorbed from damage_taken where guid=? and t between ? and ?", (g, op, en)).fetchall()
                low = [(t, h / m) for t, h, m in c.execute("select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t", (g, op, en)) if 0 < h < .35 * m]
                D = [t for t, in c.execute("select distinct t from event_row where guid=? and feature='death' and type='died' and t between ? and ?", (g, op, en))]
                for t in D: note(f"{d.split('/')[-1][:7]} {nm[-2:]}", op, t, SP.get(sp, sp), [(s, a) for q, s, a in hit if t - 6000 <= q <= t], 0, True)
                for a, b, h in episodes(low):
                    if not any(a - 3000 <= t <= b + 8000 for t in D): note("", op, a, sp, [(s, x) for q, s, x in hit if a - 6000 <= q <= a], h, False)
print("fights", fights, "median-free minutes %.0f" % (secs / 60), "| deaths by first cause of the last 6 s", dict(dead.most_common()), "| falls below 35 %% a fight %.2f:" % (sum(agg.values()) / max(fights, 1)), {k: round(v / fights, 2) for k, v in agg.most_common(8)})
for x in deaths: print("   ", x)
