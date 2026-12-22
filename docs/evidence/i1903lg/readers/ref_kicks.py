#!/usr/bin/env python3
"""ref_kicks.py CODE#FIGHT... - from the Warcraft Logs cache: every interruptible enemy cast (a spell some log's group interrupted), who stopped
it (class, spell), how long after the cast's start, and what became of the others (finished / stopped by a stun or a death)."""
import sys, importlib.machinery, importlib.util, collections as C, statistics as S
R = "/home/accoleon/wowmidnight/.claude/worktrees/mplus-refs-den"
sys.path.insert(0, R + "/tools/lib"); sys.path.insert(0, R + "/tools/mplus-compare")
l = importlib.machinery.SourceFileLoader("mc", R + "/tools/mplus-compare/mplus-compare")
m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
import inspect
fn = next(v for k, v in vars(m).items() if inspect.isfunction(v) and "RefFight(cache, code, fight, start, end" in inspect.getsource(v))
cache = m.WclCache("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
D, who, per, kicked = {}, C.defaultdict(C.Counter), C.Counter(), set()
fin = C.defaultdict(C.Counter); lat = C.defaultdict(list); rate = C.defaultdict(list); names = {}
for key in sys.argv[1:]:
    r = fn(key, cache); actors, ab = r.master(); names.update(ab); pl = r.players()
    own = r.owner()
    mins = (r.end_ms - r.start_ms) / 60000
    I = [e for e in r.events("Interrupts", "Friendlies", check=False) if e["type"] == "interrupt"]
    Cst = r.events("Casts", "Enemies", check=False)
    D[key] = (r, I, Cst, pl, own, actors)
    kicked |= {e.get("extraAbilityGameID") for e in I}
    n = C.Counter(own.get(e["sourceID"], e["sourceID"]) for e in I)
    for a, p in pl.items(): rate[p["spec"]].append((key[:4], n[a], round(n[a] / mins, 2)))
for key, (r, I, Cst, pl, own, actors) in D.items():
    began, res = {}, []
    ev = sorted([(e["timestamp"], 0, e) for e in Cst if e["type"] in ("begincast", "cast")] + [(e["timestamp"], 1, e) for e in I], key=lambda x: (x[0], x[1]))
    for t, k, e in ev:
        if k == 0:
            u = (e.get("sourceID"), e.get("sourceInstance", 0)); s = e["abilityGameID"]
            if s not in kicked: continue
            if e["type"] == "begincast":
                if u in began: fin[began[u][1]]["stopped otherwise"] += 1
                began[u] = (t, s)
            elif u in began and began[u][1] == s: fin[s]["finished"] += 1; began.pop(u)
        else:
            u = (e.get("targetID"), e.get("targetInstance", 0)); s = e.get("extraAbilityGameID"); src = own.get(e["sourceID"], e["sourceID"])
            spec = pl.get(src, {}).get("spec", "?"); by = names.get(e["abilityGameID"], e["abilityGameID"])
            fin[s]["interrupted"] += 1; who[s][f"{spec} {by}"] += 1
            if u in began and began[u][1] == s: lat[s].append(t - began.pop(u)[0])
    for u, (t, s) in began.items(): fin[s]["stopped otherwise"] += 1
print(f"{len(D)} logs\n\nspell | interrupted | finished | stopped otherwise | interrupt after the cast's start ms: 10% / median / 90%\n---|---|---|---|---")
for s, c in sorted(fin.items(), key=lambda x: -x[1]["interrupted"]):
    q = sorted(lat[s]); p = lambda f: q[min(len(q) - 1, int(f * len(q)))] if q else "-"
    print(f"{names.get(s)} {s} | {c['interrupted']} | {c['finished']} | {c['stopped otherwise']} | {p(.1)} / {p(.5)} / {p(.9)}")
print("\nspell | by whom\n---|---")
for s, c in sorted(who.items(), key=lambda x: -sum(x[1].values())): print(f"{names.get(s)} {s} | " + ", ".join(f"{k} {v}" for k, v in c.most_common(9)))
print("\nspec | log: interrupts (a minute)\n---|---")
for s, v in sorted(rate.items()): print(s, "|", ", ".join(f"{k}: {n} ({x})" for k, n, x in v))
