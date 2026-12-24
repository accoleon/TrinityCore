"""The stand of each logged party beside ours: creatures whose melee still lands on a member, and the Keen-Eyed Strikers' 1238439 on members other than the tank.

  standlog.py DB...
"""
import sys, sqlite3, importlib.util
from importlib.machinery import SourceFileLoader
from pathlib import Path
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
AT = (40, 60, 75, 90)
RUNS = ["26019547", "26582959", "26968381", "26976463", "27177711", "27217303", "27263458"]
for i, run in enumerate(RUNS, 1):
    ref = m.resolve_ref(run, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
    pl = ref.players(); hits = []; st = []
    tank = max(pl, key=lambda w: sum(1 for e in ref.events("DamageTaken", "Friendlies", 30, 60) if e.get("targetID") == w and e.get("abilityGameID") == 1))
    for e in ref.events("DamageTaken", "Friendlies", 0, 130):
        t = ref.fs(e["timestamp"]); a = e.get("abilityGameID")
        if a == 1 and e.get("targetID") in pl: hits.append((t, (e.get("sourceID"), e.get("sourceInstance") or 1)))
        if a == 1238439 and e.get("targetID") in pl and e["targetID"] != tank: st.append((t, (e.get("amount") or 0) + (e.get("absorbed") or 0)))
    f = lambda h: [len({c for t, c in h if a - 6 <= t <= a}) for a in AT]
    g = lambda x: f"{len([1 for t, _ in x if 30 <= t <= 100])} hits {sum(v for t, v in x if 30 <= t <= 100) / 1e6:.1f} M"
    print(run, "LOG ".ljust(6), "creatures in melee at 40/60/75/90", f(hits), "| 1238439 on members 30-100 s", g(st))
    for db in sys.argv[1:]:
        q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
        z, k = q.execute("select started_ms,id from keystone_run where instance_id=?", (i,)).fetchone()
        r = q.execute("select (d.t-?)/1000.0,d.source,d.spell,coalesce(d.damage,0)+coalesce(d.absorbed,0),mm.role from damage_taken d join keystone_member mm on mm.guid=d.guid and mm.keystone_run=? where d.instance_id=? and d.t<?+130000", (z, k, i, z)).fetchall()
        print(" " * 8, Path(db).stem.ljust(6), "creatures in melee at 40/60/75/90", f([(t, s) for t, s, sp, _, _ in r if sp == 0]), "| 1238439 on members 30-100 s", g([(t, v) for t, _, sp, v, ro in r if sp == 1238439 and ro != "tank"]))
