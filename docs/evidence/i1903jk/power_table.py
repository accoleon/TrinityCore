"""power_table.py EVENTS.sqlite A_MS B_MS LETTERS PLAN : Rage, Energy, combo points and mana given a minute by spell, per side.
Rows come from Bot.Debug.SpellHits (Unit::EnergizeBySpell and the scripts that call it)."""
import collections as C, json, sqlite3, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
NM = {i: r.get("Name") for i, r in wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS").by_id.items()}
db, a, b, L, plan = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5].split(',')
side = {l: plan[i % len(plan)] for i, l in enumerate(L)}; n = C.Counter(side.values()); m = (b - a) / 6e4
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); B = dict(c.execute('select guid,name from bot')); T = C.defaultdict(lambda: C.defaultdict(lambda: [0, 0, 0]))
for g, t, p in c.execute("select guid,type,payload from event where t between ? and ? and subsystem='Combat' and feature='metrics' and type in ('energize','power','refund','spend','consume','modify')", (a, b)):
    x = B.get(g, '')
    if x[-1:] not in side: continue
    d = json.loads(p); r = T[(x[:-1], d['power'], d['spell'], t)][side[x[-1]]]; r[0] += 1; r[1] += d['amount']; r[2] += d['change']
for k in sorted(T): print(*k[:3], NM.get(k[2]), k[3], {s: f"{v[0] / n[s] / m:.2f} times, {v[1] / v[0]:.1f} each, {v[2] / n[s] / m:.1f} a minute" for s, v in sorted(T[k].items())})
