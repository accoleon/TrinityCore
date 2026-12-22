"""holds.py: seconds each damage dealer holds its swing under the threat ceiling (Combat.target.threat_hold hold -> resume), inside combat
before The Hoardmonger, and the pause between casts longer than 1.6 s."""
import json, sqlite3, sys
from collections import Counter, defaultdict
import pack_lib as L
for k in ("dd5", "df3", "dg6"):
    ps = L.ours(k); con = sqlite3.connect(f"file:{ps[0].path}?mode=ro&immutable=1", uri=True); w = Counter(); hold = defaultdict(float); act = defaultdict(float)
    for s in ps:
        for g, m in s.guids.items():
            on = None
            for t, p in con.execute("select t,payload from event where guid=? and t between ? and ? and feature='target' and type='threat_hold' order by t", (g, s.start, s.start + s.hi * 1000)):
                d = json.loads(p); w[(d["what"], bool(d.get("holder")))] += 1
                if d["what"].startswith("hold"):
                    on = on or t
                elif on:
                    hold[m["spec"]] += min(30, (t - on) / 1000); on = None
            act[m["spec"]] += len(L.alive_at(s))
            c = sorted(t for t, _ in s.casts.get(m["spec"], ()))
    print(k, dict(w.most_common(8)), {x: f"{hold[x] / act[x]:.3f}" for x in act})
