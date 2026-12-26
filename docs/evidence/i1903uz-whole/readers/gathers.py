"""gathers.py ARCHIVE: the first, second and third gather of every key (the gather walk_plans of pull 1 to 3). Seconds of the key: begin (the plan), drawn (the last
creature of the pack entered combat, up to 5 s past the collapse), collapsed (the chain's collapsed / goes_on / collapse_bound row), cleared (the last of those
creatures left combat); n creatures, deaths from the begin to the clear, the tank's least yards to the walk of patrol 11000565 and the healer's most yards from the
tank from the begin to the collapse. Then every join of that patrol with what `creature_woken` names."""
from common import *
import math, statistics as S, collections
exec(open(__file__.rsplit('/', 1)[0] + '/walk.py').read())
unit = {i: (n, e) for i, e, n in c.execute("select id,entry,name from unit")}
M = collections.defaultdict(list)
joins = []
for k, (label, run, inst, start, end, route, level) in KEYS.items():
    plans = {}
    for t, g, p in rows(k, "pull", "walk_plan"):
        if p.get("result") == "planned" and p.get("gather") and p.get("pull_n") in (1, 2, 3):
            plans.setdefault(p["pull_n"], (t, p["chain"]))
    chain = rows(k, "pull", "chain")
    fights = c.execute("select cc.unit,cc.begin_ms,cc.end_ms,u.entry,cc.max_hp,cc.begin_x,cc.begin_y from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ? order by cc.begin_ms", (run, inst, start, end)).fetchall()
    tank, healer = guids(k, "tank")[0], guids(k, "healer")[0]
    died = rows(k, "death", "died")
    for n in (1, 2, 3):
        if n not in plans:
            print(f"{label} {route[-8:]} gather {n}: no plan"); continue
        b, ch = plans[n]
        col = next((t for t, g, p in chain if p.get("chain") == ch and t >= b and p.get("result") in ("collapsed", "goes_on", "collapse_bound")), None)
        nxt = min((v[0] for m, v in plans.items() if m > n), default=end)
        pack = {f[0] for f in fights if b - 1000 <= f[1] <= (col or nxt) + 5000 and f[4] > 2000000 and f[3] != 245855}
        first = {}
        for f in fights:
            if f[0] in pack and b - 1000 <= f[1]: first.setdefault(f[0], f[1])
        drawn = max(first.values(), default=None)
        ends = [f[2] for f in fights if f[0] in pack and b - 1000 <= f[1] < nxt]
        cleared = None if not ends or any(e is None for e in ends) else max(ends)
        dead = [(round(sec(k, t)), who(g)) for t, g, _ in died if b <= t <= (cleared or nxt)]
        till = col or nxt
        tp = dict((t, (x / 100, y / 100)) for t, x, y in c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?", (run, tank, b, till)))
        hp = dict((t, (x / 100, y / 100)) for t, x, y in c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?", (run, healer, b, till)))
        near = min((walk_yd(*p) for p in tp.values()), default=None)
        far = max((math.dist(p, hp[t]) for t, p in tp.items() if t in hp), default=None)
        f = lambda t: "-" if t is None else f"{sec(k, t):.0f}"
        M[route[-8:], n].append((None if drawn is None else (drawn - b) / 1000, None if col is None else (col - b) / 1000, None if cleared is None else (cleared - b) / 1000, len(dead), label, sec(k, b)))
        print(f"{label} {route[-8:]} gather {n}: begin {f(b)} drawn {f(drawn)} collapsed {f(col)} cleared {f(cleared)} | n {len(pack)} | deaths {dead} | "
              f"tank to patrol walk {near:.1f} yd | healer-tank max {far:.0f} yd" if near is not None and far is not None else f"{label} {route[-8:]} gather {n}: begin {f(b)} no samples")
    for cid, u, b, e, by, x, y in c.execute("select id,unit,begin_ms,end_ms,end_by,begin_x,begin_y from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? and unit in (select id from unit where entry=245855) and begin_x>4145 and begin_x<4210 and begin_y<-5060 order by begin_ms", (run, inst, start, end)).fetchall():
        w = c.execute("select how,(select name from unit where id=enemy),enemy_yd,notice_yd,(select name||' '||entry from unit where id=caller) from creature_woken where combat=?", (cid,)).fetchone() if c.execute("select count(*) from sqlite_master where name='creature_woken'").fetchone()[0] else None
        if w: w = (w[0], who(next((g for g, m in MEMBERS.items() if m[1] == w[1]), w[1])), w[1], round(w[2] or 0, 1), round(w[3] or 0, 1), w[4])
        hits = [(round((t - b) / 1000, 1), who(g), spell(sp)) for t, g, sp in c.execute("select t,guid,spell from damage_done where run_id=? and target=? and t between ? and ? order by t limit 3", (run, u, b - 300, b + 1500))]
        joins.append((label, route[-8:], round(sec(k, b), 1), round(e / 1000 - b / 1000) if e else None, by, w, hits))
    w = [round(walk_yd(x / 100, y / 100), 1) for x, y in c.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ?", (run, tank, start, end))]
    print(f"{label} {route[-8:]} whole key: tank least yards to the patrol walk {min(w):.1f}")
print("\nmedians, seconds after the gather's begin (keys with a value): drawn, collapsed, cleared; keys with a death; deaths")
for key, v in sorted(M.items()):
    med = lambda i: (round(S.median(x[i] for x in v if x[i] is not None)), sum(x[i] is not None for x in v)) if any(x[i] is not None for x in v) else None
    print(f"{key[0]} gather {key[1]}: keys {len(v)} | drawn {med(0)} | collapsed {med(1)} | cleared {med(2)} | keys with a death {sum(x[3] > 0 for x in v)} | deaths {sum(x[3] for x in v)} | begins at (median) {round(S.median(x[5] for x in v))}")
print("\njoins of patrol 11000565:", len({j[0] for j in joins}), "keys", sorted({j[0] for j in joins}))
for j in joins: print("  ", j)
