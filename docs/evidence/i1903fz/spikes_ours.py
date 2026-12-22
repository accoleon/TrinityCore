"""Our Bonespiked 1235405 hits in the recorded pulls: hits a minute of a living member after the first Bonespike Slam, ticks a stay, and what the hazard lane had said within the 1.5 s before each stay and
which walk held the feet.   usage: spikes_ours.py DB:RUNS ..."""
import collections, json, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev")); import hoardlib as h
alive, hits, stays, said, kinds = (collections.Counter() for _ in range(5))
for a in sys.argv[1:]:
    con, runs = h.connect(a)
    for p in h.pulls(con, runs):
        if len(p["members"]) < 5: continue
        inst = con.execute("select instance_id from encounter where id=?", (p["id"],)).fetchone()[0]
        slam = [t for t, q in con.execute("select t, payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin' and t between ? and ? order by t", (p["run"], p["start"], p["end"])) if '"spell":1235129' in q and json.loads(q)["instance_id"] == inst]
        if not slam: continue
        dead = {}
        for t, g, _ in p["deaths"]: dead.setdefault(g, p["start"] + t * 1000)
        for g, s in p["members"].items():
            end = min(dead.get(g, p["end"]), p["end"]); role = "tank" if s == "Brew" else "the four"
            if end < slam[0] + 4000: continue
            alive[role] += (end - slam[0] - 4000) / 1000; last = 0; n = 0
            for t, x, y, k, d in h.rows(con, g, slam[0], end, ["Combat.damage.taken"]):
                if d["spell"] != 1235405: continue
                hits[role] += 1
                if t - last > 700:
                    if n: stays[role, min(n, 8)] += 1
                    n = 0; w = set()
                    for (f, ty, q) in con.execute("select feature, type, payload from event where guid=? and t between ? and ?", (g, t - 1500, t + 1500)):
                        if f in ("avoid", "encounter", "movement", "move", "posture", "spacing"): q = json.loads(q); w.add(f"{f}.{ty} {q.get('what', q.get('role', ''))} {q.get('reason', q.get('outcome', ''))}".strip())
                    for z in w: said[role, z] += 1
                    kinds[role] += 1
                n += 1; last = t
            if n: stays[role, min(n, 8)] += 1
for r in alive: print(f"{r}: {alive[r]:.0f} member-seconds alive after the first slam, {hits[r]} hits, {60 * hits[r] / alive[r]:.1f} a minute, {kinds[r]} stays; ticks a stay (8 = 8 and more) {sorted((k, v) for (x, k), v in stays.items() if x == r)}")
for r in kinds:
    print(r, "within 1.5 s of the stay's first tick, share of the stays:")
    for (x, z), v in said.most_common():
        if x == r and v >= .08 * kinds[r]: print(f"   {v / kinds[r]:4.0%} {z}")
