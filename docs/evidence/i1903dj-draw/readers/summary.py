"""One row per party of a set beside its log, seconds 0 to END: deaths, melee on members other than the tank before and after the stand, creatures
the tank struck per second of the draw, the stand's second, the Spirit of Hunger's life.

  summary.py DB [END]     (from the repo root, `uv run --with click`)
"""
import sys, importlib.util, sqlite3, json
from importlib.machinery import SourceFileLoader
from pathlib import Path
from collections import Counter
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
db = sys.argv[1]; end = float(sys.argv[2]) if len(sys.argv) > 2 else 130.0
q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); cache = m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
N = {250: 'Blood', 65: 'Holy', 71: 'Arms', 262: 'Elemental', 261: 'Subtlety', 268: 'Brewmaster', 264: 'Restoration', 103: 'Feral', 260: 'Outlaw', 104: 'Guardian', 577: 'Havoc', 70: 'Retribution', 251: 'Frost'}
FIRST = {241813, 241808, 241809, 245752, 241814, 245855, 241816}; SPIRIT = 245855
U = {i: (e, n) for i, e, n in q.execute("select id,entry,name from unit")}
def draw(first, t0):
    f = sorted(first); n = min(17, len(f)); return f"{sum(1 for x in f if x <= t0 + 10):2}/{sum(1 for x in f if x <= t0 + 20):2} at +10/+20 s, 14th {f[13] - t0 if len(f) > 13 else -1:.0f}"
for inst, k, s, route in q.execute("select instance_id,id,started_ms,route from keystone_run order by instance_id").fetchall():
    run = "26968381" if route == "blood" else route.split("-")[-1]
    ref = m.resolve_ref(run, cache); pl = ref.players(); rt = next(i for i, p in pl.items() if p["role"] == "tank")
    r = m.align.ref_side(ref, 0, end); h = [x for x in r["hits"] if x[4] in FIRST]; t0 = min(x[0] for x in h); sp = [x[0] for x in h if x[4] == SPIRIT and x[0] < t0 + 90]
    lf = {}; [lf.setdefault(x[5], x[0]) for x in h if x[1] == rt]
    lm = sum(e.get("amount", 0) + e.get("absorbed", 0) for e in ref.events("DamageTaken", "Friendlies", 0, end) if e.get("abilityGameID") == 1 and e.get("targetID") in pl and e["targetID"] != rt)
    ld = sum(1 for e in ref.events("Deaths", "Friendlies", 0, end, check=False) if e.get("targetID") in pl)
    print(f"{run} LOG   deaths {ld} | melee on members {lm/1e6:.1f} M | first hit {t0:.0f}, tank struck {draw(lf.values(), t0)} | Spirit {sp[0]:.0f}-{sp[-1]:.0f} = {sp[-1]-sp[0]:.0f} s" if sp else f"{run} LOG   deaths {ld} | melee on members {lm/1e6:.1f} M | first hit {t0:.0f}, tank struck {draw(lf.values(), t0)} | no Spirit")
    who = {g: (N.get(x, x), ro) for g, x, ro in q.execute("select guid,spec,role from keystone_member where keystone_run=?", (k,))}
    tank = next(g for g, w in who.items() if w[1] == "tank"); hi = s + end * 1000
    stand = q.execute("select min(t) from event_row where instance_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand' and t>?", (inst, s)).fetchone()[0]
    st = (stand - s) / 1000 if stand else 999
    d = [((t - s) / 1000, g, u) for t, g, u in q.execute("select t,guid,target from damage_done where instance_id=? and amount>0 and t between ? and ? order by t", (inst, s, hi)) if U.get(u, (0,))[0] in FIRST]
    t0 = d[0][0]; f = {}; [f.setdefault(u, t) for t, g, u in d if g == tank]
    sp = [t for t, g, u in d if U[u][0] == SPIRIT]; one = next((u for t, g, u in d if U[u][0] == SPIRIT), None); sp = [t for t, g, u in d if u == one]
    a = Counter(); b = Counter()
    for t, g, src, x in q.execute("select t,guid,source,coalesce(damage,0)+coalesce(absorbed,0) from damage_taken where instance_id=? and spell=0 and t between ? and ?", (inst, s, hi)):
        if g != tank and g in who: (a if (t - s) / 1000 < st else b)[f"{who[g][0]} by {U.get(src, (0, '?'))[1]}"] += x
    dead = [f"{(t - s) / 1000:.0f} {who[g][0]}" for t, g in q.execute("select t,guid from event_row where instance_id=? and feature='death' and type='died' and t<? order by t", (inst, hi)) if g in who]
    big = lambda c: f"{sum(c.values())/1e6:.1f} M" + (f" ({', '.join(f'{n} {v/1e6:.1f}' for n, v in c.most_common(3))})" if c else "")
    print(f"{'':8} OURS  deaths {len(dead)} {dead or ''} | melee on members before the stand {big(a)}, after {big(b)} | first hit {t0:.0f}, tank struck {draw(f.values(), t0)} | stand {st:.0f} | Spirit {sp[0]:.0f}-{sp[-1]:.0f} = {sp[-1]-sp[0]:.0f} s" if sp else f"{'':8} OURS  deaths {len(dead)} {dead or ''} | melee on members before the stand {big(a)}, after {big(b)} | first hit {t0:.0f}, tank struck {draw(f.values(), t0)} | stand {st:.0f} | no Spirit")
