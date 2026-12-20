"""Damage taken by source ability, maximum health per member, healing done and Insatiable Hunger dispels in one window of a party.
usage: window.py DB RUN_ID SUFFIX T_FROM_MS T_TO_MS"""
import json, sqlite3, sys
from collections import Counter, defaultdict

db, run, suf, a, b = sys.argv[1], int(sys.argv[2]), sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
c = sqlite3.connect(db)
names = {g: n for g, n in c.execute("select guid, name from bot") if n.endswith(suf)}
q = lambda f, t: ((tt, names[g], json.loads(p)) for tt, g, p in c.execute(
    "select t, guid, payload from event where run_id=? and feature=? and type=? and t between ? and ? order by t", (run, f, t, a, b)) if g in names)
print(f"window {(b - a) / 1000:.1f} s")
dmg = Counter(); hits = Counter(); absb = Counter(); per = Counter(); mx = defaultdict(list)
for t, n, p in q("damage", "taken"):
    k = (p["source"], p["spell"], p["kind"])
    dmg[k] += p["damage"]; absb[k] += p["absorbed"]; hits[k] += 1; per[n] += p["damage"] + p["absorbed"]
    mx[n].append(((t - a) / 1000, p["max_hp"]))
print("damage taken by source ability (damage + absorbed, hits)")
for k, v in sorted(dmg.items(), key=lambda kv: -(kv[1] + absb[kv[0]]))[:12]:
    print(f"  {k[0]} {k[1]} {k[2]}: {v / 1e6:.2f}M + {absb[k] / 1e6:.2f}M absorbed, {hits[k]} hits")
print("taken per member (M):", {n: round(v / 1e6, 2) for n, v in per.items()})
print("maximum health first -> lowest (s):")
for n, v in mx.items():
    lo = min(v, key=lambda x: x[1])
    print(f"  {n}: {v[0][1] / 1e6:.2f}M -> {lo[1] / 1e6:.2f}M at +{lo[0]:.1f}")
heal = Counter(); over = Counter()
for t, n, p in q("heal", "done"):
    heal[n] += p.get("effective", p.get("amount", 0)); over[n] += p.get("overheal", 0)
print("healing done (effective M, overheal M):", {n: (round(heal[n] / 1e6, 2), round(over[n] / 1e6, 2)) for n in heal})
app = 0; disp = Counter(); exp = 0
for t, n, p in q("dispel", "applied"):
    app += p.get("aura") == 1238801
for t, n, p in q("dispel", "cast"):
    disp[(p.get("dispeller"), p.get("spell"), p.get("result"))] += 1
for t, n, p in q("dispel", "ended"):
    exp += p.get("aura") == 1238801 and p.get("why") != "dispel"
print(f"Insatiable Hunger applied {app}, ran out / not dispelled {exp}; dispel casts {dict(disp)}")
for t, n, p in c.execute("select t, guid, payload from event where run_id=? and feature='death' and t between ? and ? order by t", (run, a, b)):
    p = json.loads(p)
    if g := names.get(n):
        pass
    if n in names and "killer_name" in p:
        print(f"  death {names[n]} +{(t - a) / 1000:.1f} by {p['killer_name']} ({p.get('killer_spell', '')})")
