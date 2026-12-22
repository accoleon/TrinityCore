"""incense.py: the first Warding Incense use at a gather's stand in the archives unpacked in /tmp/fp (../i1903fp/README.md): when its order was given, when the last route creature by the spawn began to fight
(the earliest moment `BotDungeonPrepRules::BoonStandLatches` gives the order now), and the use against the stand. Seconds."""
import json, sqlite3
from collections import defaultdict
from lib import med
R = []
for db in ("dj", "dn", "dg", "df"):
    c = sqlite3.connect(f"file:/tmp/fp/{db}.sqlite?mode=ro&immutable=1", uri=True); names = dict(c.execute("select guid, name from bot")); P = defaultdict(list)
    for r, t, g, f, ty, p in c.execute("select run_id, t, guid, feature, type, payload from event where feature in ('boon', 'pull') or (type='order' and payload like '%\"kind\":\"boon\"%') order by run_id, t"):
        P[r, names.get(g, "??")[-2:]].append((t / 1000, f, ty, json.loads(p)))
    for v in P.values():
        use = next((e for e in v if e[1] == "boon" and e[2] == "use" and e[3]["result"] == "used"), None)
        if not use: continue
        u = use[0]; near = lambda res: [e[0] for e in v if e[2] == "chain" and e[3].get("result") == res and u - 25 < e[0] < u + 12]
        st, be = near("stand"), near("begin"); o = [e[0] for e in v if e[2] == "order" and e[3]["state"] == "issued" and u - 25 < e[0] <= u]
        guards = {e[3]["guard_spawn"] for e in v if e[1] == "boon" and e[2] == "wait" and u - 40 < e[0] <= u}; en = [e[0] for e in v if e[2] == "engaged" and e[3].get("spawn_id") in guards and u - 25 < e[0] <= u]
        if st and be and o and en: R.append((u - st[-1], o[0] - st[-1], max(en) - st[-1], be[-1] - st[-1]))
print(len(R), "uses with a stand, seconds from the stand: lower quarter / median / upper quarter")
for i, n in enumerate(("use begins (4 s cast)", "order given", "last creature by the spawn fights", "gather begins")): print(f"  {n:36}", *(round(med([r[i] for r in R], q), 1) for q in (.25, .5, .75)))
g = [max(0, r[1] - r[2]) for r in R]; print("  order earlier by", *(round(med(g, q), 1) for q in (.25, .5, .75))); n = [r[0] - x for r, x in zip(R, g)]; print("  use begins now (projected)", *(round(med(n, q), 1) for q in (.25, .5, .75)))
