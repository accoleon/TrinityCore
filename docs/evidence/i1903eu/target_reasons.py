"""target_reasons.py: seconds a damage dealer holds a target by the reason it took it (Combat.target.assist attack rows, to the next attack or
release), before The Hoardmonger, with 3+ creatures alive."""
import json, sqlite3
from collections import Counter
import pack_lib as L
for k in ("dd5", "df3", "dg6"):
    ps = L.ours(k); con = sqlite3.connect(f"file:{ps[0].path}?mode=ro&immutable=1", uri=True); c = Counter()
    for s in ps:
        al = L.alive_at(s)
        for g, m in s.guids.items():
            if m["spec"] not in ("Druid-Feral", "Warrior-Arms", "Rogue-Outlaw"):
                continue
            cur = None
            for t, p in con.execute("select t,payload from event where guid=? and t between ? and ? and feature='target' and type='assist' order by t,id", (g, s.start, s.start + s.hi * 1000)):
                d = json.loads(p); u = (t - s.start) / 1000
                if cur:
                    c[cur[1]] += sum(al.get(q, 0) >= 3 for q in range(int(cur[0]), int(u)))
                r = d.get("reason", "")
                r = "controller order" if "controller's" in r else "chain" if r.startswith("chain") else r
                cur = (u, r) if d.get("what") == "attack" else None
    n = sum(c.values()); print(k, {a: round(b / n, 3) for a, b in c.most_common(9)}, f"{n} s")
