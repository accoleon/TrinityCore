#!/usr/bin/env python3
"""ours_bellows.py DB:RUN [JSON]: every bellow of our Hoardmonger pulls, member by member (the columns of ref_bellows.py; `original` is after the member's own reductions)."""
import sys, json, sqlite3, collections
from pathlib import Path
db, run = sys.argv[1].rsplit(":", 1); run = int(run); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
DEF = {int(x) for x in open(Path(__file__).parent / "defensives.txt").read().split() if x.isdigit()}
B = {1234681: "Ravenous", 1235125: "Hearty"}; SPEC = {"Viad": "Brewmaster", "Kuko": "Restoration", "Tufl": "Feral", "Tret": "Arms", "Saed": "Outlaw"}
names = dict(c.execute("select guid,name from bot")); G = collections.defaultdict(dict)
for g, n in names.items():
    if n[:4] in SPEC: G[n[-2:]][g] = SPEC[n[:4]]
lvl = {n[-2:]: json.loads(p).get("level") for n, p in ((names.get(g, "??"), p) for g, p in c.execute("select guid,payload from event where run_id=? and feature='run' and type='keystone'", (run,)))}
out = []; f = lambda x: f"{x / 1e3:.0f}"
for eid, inst, o, z, res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    pg = [g for g, in c.execute("select guid from encounter_player where encounter=?", (eid,))]
    if not pg: continue
    suf = names[pg[0]][-2:]; mem = {g: G[suf][g] for g in pg if g in G[suf]}
    ev = {}
    for g in mem:
        ev[g] = [(t - o, k, json.loads(p)) for t, k, p in c.execute("select t,feature||'.'||type,payload from event where guid=? and t between ? and ? and subsystem='Combat' and ((feature='damage' and type='taken') or (feature='heal' and type='done') or (feature='cooldown' and type='cast') or (feature='rotation' and type='cast') or (feature='metrics' and type='aura')) order by t,id", (g, o - 15000, z))]
    heals = collections.defaultdict(list); G2 = {names[g]: g for g in mem}
    for g in mem:
        for t, k, p in ev[g]:
            if k == "heal.done" and p["target"] in G2: heals[G2[p["target"]]].append((t, p, g))
    dead = {}
    for t, g, s in c.execute("select t_ms,guid,spell from encounter_death where encounter=? order by t_ms", (eid,)):
        if t > 10 ** 9: t -= o
        dead.setdefault(g, (t, s))
    tm = []
    for t in sorted(t for g in mem for t, k, p in ev[g] if k == "damage.taken" and p["spell"] in B and p["kind"] == "spell"):
        if not tm or t - tm[-1] > 15000: tm.append(t)
    fd = min(dead.values(), default=None)
    print(f"\n## {suf} +{lvl.get(suf)} encounter {eid} {res} {(z - o) / 1000:.0f} s, first death {fd and round(fd[0] / 1000, 1)} s")
    for n, t in enumerate(tm, 1):
        print(f"bellow {n} at {t / 1000:.1f} s")
        for g, sp in mem.items():
            tk = [(x - t, p) for x, k, p in ev[g] if k == "damage.taken" and t - 400 <= x <= t + 11000]; m = [(x, p) for x, p in tk if p["spell"] in B]
            if not m: continue
            hit = [p for x, p in m if p["kind"] == "spell"]; per = [p for x, p in m if p["kind"] != "spell"]; S = lambda L, k: sum(float(p[k]) for p in L)
            bb = [(x - t, p) for x, k, p in ev[g] if k == "damage.taken" and x < t - 400] ; hp0 = float(m[0][1]["hp"]) + float(hit[0]["health_removed"]) if hit else 0
            hp0 = float(hit[0]["hp"]) if hit else 0; mx = float(m[0][1]["max_hp"]); low = min(float(p["hp"]) - 0 for x, p in m)
            h = [(p, w) for x, p, w in heals[g] if t <= x <= t + 10500]; up = set()
            for x, k, p in ev[g]:
                if x <= t and k == "metrics.aura" and p["spell"] in DEF: (up.add if p["what"] in ("apply", "refresh", "stack") else up.discard)(p["spell"])
            ab = collections.Counter()
            for x, p in m:
                for q in filter(None, p["absorbs"].split(",")): ab[int(q.split(":")[0])] += int(q.split(":")[1])
            cast = [f"{p['spell']}@{(x - t) / 1000:+.0f}" for x, k, p in ev[g] if k in ("cooldown.cast",) and t - 10000 <= x <= t + 8000 and p["spell"] in DEF]
            r = dict(party=suf, level=lvl.get(suf), pull=eid, n=n, t=t / 1000, spec=sp, hit=S(hit, "original"), tick=S(per, "original"), nticks=len(per), absorbed=S([p for x, p in m], "absorbed"), removed=S([p for x, p in m], "health_removed"), other=S([p for x, p in tk if p["spell"] not in B], "health_removed"),
                     hp_after=hp0, removed_hit=S(hit, "health_removed"), max=mx, low=low, heal=sum(float(p["effective"]) for p, w in h), selfheal=sum(float(p["effective"]) for p, w in h if w == g), up=sorted(up), casts=cast, absorbs=dict(ab), dead=dead.get(g, (None,))[0], alive=sum(1 for q in mem if q not in dead or dead[q][0] > t - 400), res=res)
            out.append(r)
            print(f"  {sp:11} original {f(r['hit'])}+{f(r['tick'])} ({r['nticks']}) absorbed {f(r['absorbed'])} other {f(r['other'])} | max {f(mx)}, hp logged at the hit {f(hp0)} removed {f(r['removed_hit'])}, lowest {f(low)}, healed {f(r['heal'])} own {f(r['selfheal'])} | up {r['up']} | {' '.join(cast)}{'  DIES ' + str(round((r['dead'] - t) / 1000, 1)) if r['dead'] and 0 <= r['dead'] - t <= 11000 else ''}")
if len(sys.argv) > 2: json.dump(out, open(sys.argv[2], "w"))
