#!/usr/bin/env python3
"""ab_compare.py EVENTS.sqlite START_MS END_MS LETTERS [--z 5] [--all SPELL,...] : each batch against the base parties, by bot and spell.

Lines: normal hit size, critical share, hits and casts a minute, aura applications and uptime; only where the two sides differ by
more than --z standard errors (sizes) or 25% and 5 Poisson errors (rates).
"""
import argparse, json, math, sqlite3, sys
from collections import defaultdict
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
ap = argparse.ArgumentParser(); ap.add_argument("db"); ap.add_argument("a", type=int); ap.add_argument("b", type=int); ap.add_argument("letters")
ap.add_argument("--z", type=float, default=5); ap.add_argument("--bot"); ap.add_argument("--spells")
A = ap.parse_args()
NAMES = {i: r.get("Name") for i, r in wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS").by_id.items()}
plan = (["base", "base", "1", "2", "3", "4"]) * 9
side = dict(zip(A.letters, plan))
db = sqlite3.connect(f"file:{A.db}?mode=ro", uri=True)
bots = {g: n for g, n in db.execute("select guid,name from bot") if n[:-1] in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax") and n[-1] in side}
size, crit, rate, up, open_, tot = defaultdict(list), defaultdict(lambda: [0, 0]), defaultdict(int), defaultdict(float), {}, defaultdict(float)
mins = (A.b - A.a) / 60000
for t, g, ty, p in db.execute("select t,guid,subsystem||'.'||feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat' and feature in ('damage','heal','metrics','rotation')", (A.a, A.b)):
    if g not in bots: continue
    n = bots[g]; k0 = (n[:-1], side[n[-1]])
    if ty in ("Combat.damage.done", "Combat.heal.done"):
        d = json.loads(p); w = "dmg" if "damage" in ty else "heal"
        s = d["spell"]; key = k0 + (w, s, d.get("source_entry", 0) if s == 0 else 0)
        rate[key] += 1; crit[key][bool(d.get("crit"))] += 1; tot[k0 + (w,)] += d["amount"]
        size[key + (bool(d.get("crit")),)].append(d["amount"])
    elif ty == "Combat.metrics.aura":
        d = json.loads(p)
        if not d.get("tracked"): continue
        key = k0 + ("aura", d["spell"], 0); o = (g, d["spell"], d.get("caster"))
        if d["what"] == "apply": rate[key] += 1; open_[o] = t
        elif o in open_: up[key] += t - open_.pop(o)
    elif ty in ("Combat.rotation.cast_verified", "Combat.rotation.cast_unverified"):
        d = json.loads(p)
        rate[k0 + ("cast", d["spell"], 0)] += 1
for (g, s, c), t in open_.items():
    n = bots[g]; up[(n[:-1], side[n[-1]], "aura", s, 0)] += A.b - t
nb = defaultdict(int)
for l in A.letters: nb[side[l]] += 1
ms = lambda v: (sum(v) / len(v), (sum((x - sum(v) / len(v)) ** 2 for x in v) / max(1, len(v) - 1) / len(v)) ** .5)
want = {int(x) for x in A.spells.split(",")} if A.spells else None
for bot in ("Kukokarn", "Viadok", "Tuflashor", "Tretrarreis", "Saedragliax"):
    if A.bot and A.bot != bot: continue
    for b in sorted({s for s in side.values() if s != "base"}):
        print(f"## {bot} batch {b}: damage with/without {tot[(bot,'base','dmg')]/nb['base']/mins/1e6:.1f}/{tot[(bot,b,'dmg')]/nb[b]/mins/1e6:.1f} M/min, heal {tot[(bot,'base','heal')]/nb['base']/mins/1e6:.1f}/{tot[(bot,b,'heal')]/nb[b]/mins/1e6:.1f}")
        for key in sorted({k[2:] for k in rate if k[0] == bot and k[1] in ("base", b)}, key=str):
            kb, kv = (bot, "base") + key, (bot, b) + key
            if want and key[1] not in want: continue
            o = []
            for c in (False, True):
                x, y = size[kb + (c,)], size[kv + (c,)]
                if len(x) > 20 and len(y) > 20:
                    (m1, e1), (m2, e2) = ms(x), ms(y)
                    if want or abs(m1 - m2) > A.z * math.hypot(e1, e2) and abs(m1 / m2 - 1) > .02:
                        o.append(f"{'crit' if c else 'hit'} {m1/1e3:.1f}k/{m2/1e3:.1f}k x{m1/m2:.3f}+-{m1/m2*math.hypot(e1/m1,e2/m2):.3f}")
            r1, r2 = rate[kb], rate[kv]; f1, f2 = r1 / nb["base"] / mins, r2 / nb[b] / mins
            if want or abs(f1 - f2) > 5 * math.sqrt(r1 / nb["base"] ** 2 + r2 / nb[b] ** 2 + 1e-9) / mins and abs(f1 - f2) > .25 * max(f1, f2):
                o.append(f"rate {f1:.2f}/{f2:.2f}")
            if key[0] == "aura":
                u1, u2 = up[kb] / nb["base"] / (A.b - A.a), up[kv] / nb[b] / (A.b - A.a)
                if want or abs(u1 - u2) > .06: o.append(f"up {u1:.0%}/{u2:.0%}")
            elif key[0] != "cast" and r1 > 100 and r2 > 100:
                c1, c2 = crit[kb][1] / r1, crit[kv][1] / r2
                if want or abs(c1 - c2) > 4.5 * math.sqrt(c1 * (1 - c1) / r1 + c2 * (1 - c2) / r2 + 1e-9) and abs(c1 - c2) > .02: o.append(f"critical {c1:.0%}/{c2:.0%}")
            if o: print("  ", key[0], key[1], NAMES.get(key[1], "Melee" if key[1] == 0 else "?"), key[2] or "", "; ".join(o))
