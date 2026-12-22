"""replay.py: the recorded Earth Bolts and Healing Breezes of the +24 parties through the merge's planner and this branch's (sim.cpp, build.sh first), and
generated gathers of one, two and four Earthwhisper Tenders (route pulls 1-12 hold five; the projected gathers of 7, 11 and 17 creatures one, one and four).
A finished Earth Bolt is priced at what the recorded ones took; a cast the archive ended by the caster's death ends so in the replay."""
import collections, pickle, statistics as st, subprocess, sys
from causes import O, SP
NAMES = ("Viad", "Tret", "Saed", "Tufl", "Kuko"); STOPS = ((0, 119381), (0, 115078), (1, 107570), (1, 46968), (2, 408), (2, 2094))
bk = lambda n: "11+" if n >= 11 else "7-10" if n >= 7 else "4-6" if n >= 4 else "1-3"
def line(p, o, t0):
    by = {n[:4]: v for n, v in o["m"].items()}; f = [p, o["t"] - t0 + 10000, o["ms"], int(o["spell"] == 1297696), o["cguid"], (o["end"] - t0 + 10000) if o["how"] == "died" else -1]
    for n in NAMES: v = by.get(n) or dict(up=False, yd=None, yd2=None); a = v["yd"] if v["yd"] is not None else v["yd2"]; b = v["yd2"] if v["yd2"] is not None else a; f += [int(v["up"] and a is not None), round(a if a is not None else 999, 1), round(b if b is not None else 999, 1)]
    for m, s in STOPS: f.append(round((by.get(NAMES[m]) or {"stop": {}})["stop"].get(s, -1), 1))
    return " ".join(map(str, f))
al = [o for o in O if o["spell"] in SP and o["entry"] == 241814 and o["how"] != "stopped"]
parties = collections.defaultdict(list)
for o in al: parties[o["party"]].append(o)
rows = []; out = open("/tmp/fn/casts.txt", "w")
for i, (p, v) in enumerate(parties.items()):
    v.sort(key=lambda o: o["t"]); t0 = v[0]["t"]
    for o in v: rows.append(o); out.write(line(i, o, t0) + "\n")
out.close()
here = lambda o: sum(v["up"] and min(v["yd"] if v["yd"] is not None else 999, v["yd2"] if v["yd2"] is not None else 999) <= 60 for v in o["m"].values())
pool = [o for o in al if here(o) == 5 and o["alive"] >= 4]
with open("/tmp/fn/pool.txt", "w") as f: f.writelines(line(0, o, o["t"]) + "\n" for o in pool)
DMG = {s: st.mean(o["dmg"] for o in al if o["spell"] == s and o["how"] == "completed") for s in SP}
if __name__ == "__main__":
    res = {}
    for v in ("old", "new"):
        x = subprocess.run([f"/tmp/fn/sim_{v}", "replay", "/tmp/fn/casts.txt"], capture_output=True, text=True, check=True).stdout
        for l in x.splitlines(): _, i, how, stop, at = l.split(); res[v, int(i) - 1] = (how, int(stop), int(at))
    secs = collections.Counter()
    for (n, t), s in pickle.load(open("/tmp/fn/ours.pkl", "rb"))[1].items():
        if t: secs[bk(n)] += s; secs["Tenders %d" % min(t, 3)] += s; secs["all"] += s
    G = collections.defaultdict(collections.Counter)
    for i, o in enumerate(rows):
        for k in ("all", bk(o["alive"]), "Tenders %d" % min(o["casters"], 3)) + (("party present",) if here(o) >= 3 else ()):
            c = G[k]; c["begun"] += 1; c["archive"] += o["how"] == "completed"
            for v in ("old", "new"): c[v] += res[v, i][0] == "f"; c[v + " k"] += (res[v, i][0] == "f") * DMG[o["spell"]] / 1e3; c[v + " stop"] += res[v, i][0] == "s"
            c["archive k"] += (o["how"] == "completed") * DMG[o["spell"]] / 1e3; c["saved from old"] += res["old", i][0] == "f" and res["new", i][0] != "f"; c["lost by new"] += res["old", i][0] != "f" and res["new", i][0] == "f"
    print("recorded casts: begun | finished in the archive, merged planner, this branch | of begun | a minute with a Tender | k damage a minute | newly stopped, newly finished")
    for k in ("all", "party present", "1-3", "4-6", "7-10", "11+", "Tenders 1", "Tenders 2", "Tenders 3"):
        c = G[k]; m = secs[k] / 60 or float("nan"); n = c["begun"]
        print(f"{k:14s} {n:5d} | {c['archive']:4d} {c['old']:4d} {c['new']:4d} | {100 * c['archive'] / n:4.1f}% {100 * c['old'] / n:4.1f}% {100 * c['new'] / n:4.1f}% | {c['archive'] / m:4.2f} {c['old'] / m:4.2f} {c['new'] / m:4.2f} | {c['archive k'] / m:4.0f} {c['old k'] / m:4.0f} {c['new k'] / m:4.0f} | {c['saved from old']} {c['lost by new']}")
    print("\ngenerated gathers (pool of", len(pool), "recorded distances): Tenders, seconds | a minute: begun, interrupted, stopped, finished Earth Bolts; finished Healing Breezes; stops cast | k damage a second")
    for nm, t, s in (("7 creatures, route pulls 1-3, 7, 8", 1, 99), ("11 creatures, route pulls 4-6, 8, 9", 1, 100), ("two Tenders", 2, 110), ("three Tenders", 3, 115), ("17 creatures, route pulls 10-12", 4, 121)):
        for v in ("old", "new"):
            x = subprocess.run([f"/tmp/fn/sim_{v}", "gather", "/tmp/fn/pool.txt", "11", str(t), str(s), "400"], capture_output=True, text=True, check=True).stdout.splitlines(); b, h = x[0].split(), x[1].split()
            print(f"{nm:38s} {'merged' if v == 'old' else 'branch'} {t} {s:4d} | {b[3]:>5s} {b[5]:>5s} {b[7]:>5s} {b[11]:>5s}; {h[11]:>5s}; {x[2].split()[2]:>5s} | {float(b[11]) * DMG[1241214] / 60 / 1e3:4.0f}")
