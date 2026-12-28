"""What our own target changes cost, from the archive alone. usage: change-cost.py ARCHIVE

A change: two consecutive swings of a melee damage dealer on different creatures, 0.1 s or more apart, while the party damaged PACK or
more creatures within 3 s. Kinds: the old creature died; the new one is kill-first; back from a kill-first one; both live on (`alive`).
"""
import bisect, json, sqlite3, statistics as st, sys
from collections import Counter, defaultdict
PACK, FIRST = 4, {245567, 246591, 248666, 272074, 244759}
NAME = {71: "Arms", 259: "Assassination", 260: "Outlaw", 261: "Subtlety", 103: "Feral", 577: "Havoc"}
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
q = lambda s, *a: con.execute(s, a).fetchall()
ent = dict(q("select id, entry from unit"))
A = defaultdict(lambda: defaultdict(list))
W = defaultdict(Counter)
F = Counter()
for kid, run, inst, a, b in q("select id, run_id, instance_id, started_ms, coalesce(ended_ms, (select max(t) from damage_done)) from keystone_run"):
    mem = dict(q("select guid, spec from keystone_member where keystone_run=?", kid))
    names = {n: g for g, n in q("select guid, name from keystone_member where keystone_run=?", kid)}
    hits = q(f"select t, target from damage_done where run_id=? and guid in ({','.join(map(str, mem))}) and t between ? and ? order by t", run, a, b)
    hits = [(t, u) for t, u in hits if ent.get(u)]
    ht, last = [t for t, _ in hits], {u: t for t, u in hits}
    samp = defaultdict(list)
    for t, u, x, y, h, m in q("select t, unit, x, y, hp, max_hp from creature_sample where instance_id=? and run_id=? and t between ? and ? order by t", inst, run, a, b):
        samp[u].append((t, x / 100, y / 100, h, m))
    def near(u, t):
        s = samp.get(u, [])
        i = min(bisect.bisect_left(s, (t,)), len(s) - 1)
        return s[i] if s and abs(s[i][0] - t) < 1500 else None
    own = defaultdict(list)
    for t, g, ty, p in q("select t, guid, type, payload from event_row where run_id=? and t between ? and ? and json_extract(payload,'$.instance_id')=? and type in ('strike_order','priority_enemy','finish_order')", run, a, b, inst):
        d = json.loads(p)
        if ty == "priority_enemy":
            for g in mem:
                own[g].append((t, ty))
        elif d["member"] in names:
            own[names[d["member"]]].append((t, ty))
    for g, spec in mem.items():
        if spec not in NAME:
            continue
        sw = []
        for t, u in q("select t, target from damage_white where guid=? and run_id=? and t between ? and ? order by t", g, run, a, b):
            if sw and t - sw[-1][0] < 100 and u != sw[-1][1]:
                continue
            sw.append((t, u))
        same = [y[0] - x[0] for x, y in zip(sw, sw[1:]) if x[1] == y[1] and y[0] - x[0] < 4000]
        usual = st.median(same) if same else 1500
        rows = [(t, json.loads(p)) for t, p in q("select t, payload from event_row where guid=? and run_id=? and t between ? and ? and subsystem='Combat' and feature='target' and type='assist' order by t", g, run, a, b)]
        rt = [t for t, _ in rows]
        S = A[spec]
        for (t0, u), (t1, v) in zip(sw, sw[1:]):
            n = len({x for _, x in hits[bisect.bisect_left(ht, t1 - 3000):bisect.bisect_right(ht, t1)]})
            if n < PACK:
                continue
            S["min"].append(min(t1 - t0, 4000) / 60000)
            if u == v or u not in last or v not in last:
                continue
            lives = (last[u] - t1) / 1000
            kind = "died" if lives < .3 else "to kill-first" if ent[v] in FIRST else "from kill-first" if ent[u] in FIRST else "alive"
            seq = rows[bisect.bisect_left(rt, t0 - 300):bisect.bisect_right(rt, t1 + 50)]
            att = next((d["reason"] for _, d in reversed(seq) if d["what"] == "attack"), "no row")
            if "focus order" in att:
                src = {ty for t, ty in own[g] if t0 - 1200 <= t <= t1}
                att = "focus order: " + ("strike step" if "strike_order" in src else "finisher" if "finish_order" in src else "priority enemy" if "priority_enemy" in src else "given again")
            elif "guard order" in att or "escort order" in att:
                att = att.split("order")[0].replace("the controller's", "") + "order"
            W[spec][(kind, att)] += 1
            S[kind].append(max(0, min(t1 - t0, 8000) - usual) / 1000)
            if kind != "alive":
                continue
            F[(ent[u] == ent[v], att)] += 1
            S["lives"].append(lives)
            S["back"].append(any(x == u for t, x in sw if t > t1))
            S["back4"].append(any(x == u for t, x in sw if t1 < t < t1 + 4000))
            S["outlived"].append(last[u] > last[v])
            p, r = near(u, t1), near(v, t1)
            if p and r:
                S["cleave"].append(((p[1] - r[1]) ** 2 + (p[2] - r[2]) ** 2) ** .5 <= 8)
                S["lower"].append(r[3] < p[3])
pc = lambda x: f"{100 * sum(x) / len(x):4.0f}%" if x else "   -"
mean = lambda x: f"{st.mean(x):4.2f}" if x else "   -"
print("a minute of pack fight: old died / to kill-first / from kill-first / both live on; seconds of swinging lost at one of each; of the last kind:")
for s, S in A.items():
    M = sum(S["min"])
    print(f"{NAME[s]:14} {M:4.0f} min  " + " / ".join(f"{len(S[k]) / M:4.2f}" for k in ("died", "to kill-first", "from kill-first", "alive"))
          + "   lost s " + " / ".join(mean(S[k]) for k in ("died", "to kill-first", "from kill-first", "alive"))
          + f"   old lives on {st.median(S['lives']):4.1f} s, struck again {pc(S['back'])}, within 4 s {pc(S['back4'])}, old outlives new {pc(S['outlived'])}, both within 8 yd {pc(S['cleave'])}, new has less health {pc(S['lower'])}")
T = Counter()
for s, c in W.items():
    T.update({k: n for k, n in c.items()})
print("\nboth live on, all specializations, by the row before the change")
for (k, r), n in T.most_common():
    if k == "alive" and n >= 8:
        print(f"{n:5} {r}   (same kind of creature: {F[(True, r)]})")
