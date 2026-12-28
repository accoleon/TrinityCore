"""tombdps.py DB...: the waves of our keys with a Pulverize inside 10 s: damage per second on tombs and on the rest in the first 6 s, by member."""
import sqlite3, sys, json, collections, statistics as st
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); name = db.split("/")[-1][:3]; agg = []
    casts = [(json.loads(p)["instance_id"], t) for t, p in c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%'")]
    unit = {i: e for i, e in c.execute("select id,entry from unit")}
    for k, inst in enumerate(r[0] for r in c.execute("select distinct instance_id from keystone_run order by 1").fetchall()):
        run, m = c.execute("select id,started_ms from keystone_run where instance_id=? order by id desc", (inst,)).fetchone()
        spec = dict(c.execute("select guid,spec from keystone_member where keystone_run=?", (run,)))
        waves = collections.defaultdict(list)
        for u, b, e in c.execute("select unit,begin_ms,end_ms from creature_combat where instance_id=? order by begin_ms", (inst,)):
            if unit[u] == 246591:
                w = next((q for q in waves if abs(q - b) < 1500), b); waves[w].append(((e or b) - b) / 1000)
        for w, ends in waves.items():
            l = next((t for i, t in casts if i == inst and w + 3000 < t < w + 10500), None)
            if not l: continue
            tomb = collections.Counter(); other = collections.Counter(); st_ = set()
            for q in ("select guid,target,amount from damage_done", "select guid,target,original from damage_white", "select guid,target,original from damage_pet_white"):
                for g, tg, n in c.execute(q + " where instance_id=? and t between ? and ?", (inst, w, w + 6000)):
                    if unit.get(tg) == 246591: tomb[g] += n or 0
                    else: other[g] += n or 0; st_.add(tg)
            agg.append((sum(tomb.values()) / 6000, sum(other.values()) / 6000, max(ends), len(ends)))
            print(f"{name} {chr(97+k)} {(w-m)/1000:.0f} strike +{(l-w)/1000:.1f} tomb dps {agg[-1][0]:.0f}k other {agg[-1][1]:.0f}k others struck {len(st_)} ends {sorted(round(x,1) for x in ends)} by " + ", ".join(f"{spec.get(g)} {tomb[g]//6000}/{other[g]//6000}" for g in sorted(spec, key=lambda g: -tomb[g])))
    for n in (3, 4, 5):
        a = [x for x in agg if x[3] == n]
        if a: print(f"== {name} waves of {n} tombs {len(a)}: tomb dps med {st.median(x[0] for x in a):.0f}k other {st.median(x[1] for x in a):.0f}k last end med {st.median(x[2] for x in a):.1f}")
