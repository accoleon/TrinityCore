"""tombs.py DB... [--until S] [--rows]: every Glacial Tomb round a member, the Pulverize after it and the member's walk out.

A tomb: the member's `avoid/hazard` rows root_held and root_ended with a Glacial Tomb 246591 beside it. Its strike: the first
Pulverize 1240280 landing after the tomb came, within AHEAD seconds. Creature guids repeat between instances: every read names the instance."""
import sqlite3, sys, json, math, bisect, collections, statistics as st

AHEAD, REACH, SPEED, REACT = 10.0, 13.5, 7.0, 0.5


def tombs(db, until):
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    R = q.execute("select max(run_id) from keystone_run").fetchone()[0]
    keys, rows = [], []
    for kid, i, s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?", (R,)).fetchall():
        end = s + until * 1000
        mem = {g: (n, sp, ro) for g, n, sp, ro in q.execute("select guid,name,spec,role from keystone_member where keystone_run=?", (kid,))}
        W = (R, i, s, end)
        av = collections.defaultdict(list)
        for t, u, x, y, sp, hp in q.execute("select t,unit,c.x,c.y,spell,hp from creature_sample c join unit on id=unit where run_id=? and instance_id=? and t between ? and ? and entry=241869 order by t", W):
            av[u].append((t, x / 100, y / 100, sp, hp))
        tomb = [(t, x / 100, y / 100) for t, x, y in q.execute("select t,c.x,c.y from creature_sample c join unit on id=unit where run_id=? and instance_id=? and t between ? and ? and entry=246591 order by t", W)]
        pos = collections.defaultdict(list)
        for t, g, x, y, hp in q.execute("select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t", W):
            pos[g].append((t, x / 100, y / 100, hp))
        low = dict(q.execute("select low,id from unit where entry=241869"))
        lands, roots, stays = [], collections.defaultdict(list), []
        for t, g, p in q.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='hazard' and feature='avoid' order by t", W):
            d = json.loads(p); w = d.get("what")
            if w == "strike_landed" and d["spell_id"] == 1240280:
                u = low.get(int(d["source_guid"].split("-")[-1], 16))
                if not any(abs(t - a) < 700 and u == b for a, b in lands): lands.append((t, u))
            elif w in ("root_held", "root_ended"): roots[g].append((t, w))
            elif w == "stay_for_prison": stays.append((t, g))
        hits = [(t, g, d + a, mx, k, j) for t, g, d, a, mx, k, j in q.execute("select t,guid,damage,absorbed,max_hp,killed,source from damage_taken where run_id=? and instance_id=? and t between ? and ? and spell=1240280 and damage+absorbed>0", W)]
        for t, g, *_ in hits:
            u = _[3]
            if not any(abs(t - a) < 700 for a, b in lands): lands.append((t, u))
        lands.sort()
        dead = [(t, g) for t, g in q.execute("select t,guid from damage_taken where run_id=? and instance_id=? and t between ? and ? and killed=1", W)]

        def at(L, t):
            j = bisect.bisect(L, (t,)); c = [L[k] for k in (j - 1, j) if 0 <= k < len(L)]
            return min(c, key=lambda r: abs(r[0] - t)) if c else None
        for g, L in roots.items():
            if g not in mem: continue
            for n, (t, w) in enumerate(L):
                if w != "root_held": continue
                e = L[n + 1][0] if n + 1 < len(L) else None
                p = at(pos[g], t)
                if not p or not any(t - 200 <= a <= (e or t) + 1200 and math.hypot(b - p[1], c - p[2]) < 3 for a, b, c in tomb): continue
                died = next((a for a, b in dead if b == g and t <= a and (e is None or a <= e + 300)), None)
                land = next(((a, u) for a, u in lands if t < a <= t + AHEAD * 1000), None)
                r = dict(db=db, key=kid, t=(t - s) / 1000, name=mem[g][0], spec=mem[g][1], role=mem[g][2], end=(e - t) / 1000 if e else None, died=died is not None, land=None)
                if land and av.get(land[1]):
                    a = at(av[land[1]], land[0] - 1500); d = math.hypot(p[1] - a[1], p[2] - a[2])
                    r.update(land=(land[0] - t) / 1000, yd=d, inside=d < REACH, need=max(0, REACH - d) / SPEED + REACT)
                    r["spare"] = r["land"] - (e - t) / 1000 - r["need"] if e else -99
                    r["hit"] = next((round(100 * h[2] / h[3]) for h in hits if h[1] == g and abs(h[0] - land[0]) < 700), 0)
                    r["killed"] = any(h[4] for h in hits if h[1] == g and abs(h[0] - land[0]) < 700)
                    r["out"] = None
                    if e:
                        for v in pos[g]:
                            if v[0] >= e and math.hypot(v[1] - a[1], v[2] - a[2]) >= REACH: r["out"] = (v[0] - e) / 1000; break
                rows.append(r)
        keys.append(dict(db=db, key=kid, casts=len(lands), hits=len(hits), hits_tank=sum(mem[h[1]][2] == "tank" for h in hits if h[1] in mem), killed=sum(bool(h[4]) for h in hits),
            hits_tombed=sum(any(x["name"] == mem[h[1]][0] and x["key"] == kid and x["db"] == db and x["t"] <= (h[0] - s) / 1000 <= x["t"] + 10 for x in rows) for h in hits if h[1] in mem), stays=len(stays), deaths=len(dead)))
    return keys, rows


def q3(v):
    v = sorted(v)
    return f"n {len(v)} median {st.median(v):.1f} p75 {v[int(.75*(len(v)-1))]:.1f} p90 {v[int(.9*(len(v)-1))]:.1f}" if v else "n 0"


if __name__ == "__main__":
    a = sys.argv[1:]; until = 420
    if "--until" in a: j = a.index("--until"); until = int(a[j + 1]); del a[j:j + 2]
    show = "--rows" in a; a = [x for x in a if x != "--rows"]
    K, T = [], []
    for db in a:
        k, r = tombs(db, until); K += k; T += r
    print("keys", len(K), "Pulverize casts landed", sum(k["casts"] for k in K), "hits", sum(k["hits"] for k in K), "on the tank", sum(k["hits_tank"] for k in K), "on members tombed within 10 s", sum(k["hits_tombed"] for k in K), "deadly", sum(k["killed"] for k in K), "deaths", sum(k["deaths"] for k in K), "stay_for_prison", sum(k["stays"] for k in K))
    S = [r for r in T if r["land"]]
    print("tombs", len(T), "with a strike within", AHEAD, "s:", len(S), "inside its reach:", sum(r["inside"] for r in S))
    for n, L in (("no strike", [r for r in T if not r["land"]]), ("strike, outside", [r for r in S if not r["inside"]]), ("strike, inside", [r for r in S if r["inside"]])):
        for ro in ("dps", "healer", "tank"):
            print(f"{n:16} {ro:7} stood s", q3([r["end"] for r in L if r["end"] and not r["died"] and r["role"] == ro]))
    I = [r for r in S if r["inside"]]
    print("strike s after the tomb came:", q3([r["land"] for r in I]))
    for ro in ("dps", "healer", "tank"):
        L = [r for r in I if r["role"] == ro]
        print(f"inside {ro:7} {len(L)} freed with time to walk out {sum(r['spare']>=0 for r in L)} ({100*sum(r['spare']>=0 for r in L)/max(1,len(L)):.0f} %) hit {sum(r['hit']>0 for r in L)}; hit though in time {sum(r['hit']>0 and r['spare']>=0 for r in L)}; yd to Avatar {q3([r['yd'] for r in L])}")
    print("from the tomb's end to outside:", q3([r["out"] for r in I if r["out"] is not None]))
    if show:
        for r in I:
            if r["hit"]: print({k: (round(v, 1) if isinstance(v, float) else v) for k, v in r.items() if k not in ("db", "inside")}, r["db"][-10:])
