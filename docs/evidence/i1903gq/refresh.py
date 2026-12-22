#!/usr/bin/env python3
"""refresh.py DB [SPELL [RUN]]: every barrier of the absorb SPELL (default Soulcoil Barrier 1307578) applied (Bot.Debug.SpellHits = 1) on a member whose last one is under 20 s old and not used up:
the amount before, what the member's hits took of it, what was left, the new amount, and new amount less what was left (one fresh barrier when the refresh is right)."""
import sqlite3, sys, json, re
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); S = int(sys.argv[2]) if len(sys.argv) > 2 else 1307578; R = int(sys.argv[3]) if len(sys.argv) > 3 else c.execute("select max(run_id) from run").fetchone()[0]
nm = dict(c.execute("select guid,name from bot")); ev = []
for t, g, ty, p in c.execute(f"select t,guid,type,payload from event where run_id={R} and ((type='spellhit' and payload like '%\"spell\":{S}%' and payload like '%absorb_apply%') or (feature='damage' and type='taken' and payload like '%{S}:%')) order by t,id"):
    d = json.loads(p); x = re.search(rf"(?<!\d){S}:(\d+)", d.get("absorbs", ""))
    if ty == "spellhit" or x: ev.append((t, 1, d["victim"], d["amount"]) if ty == "spellhit" else (t, 0, nm.get(g), int(x[1])))
B = {}; n = 0; r = 0
for t, k, m, a in ev:
    if not k:
        if m in B: B[m][2] += a
        continue
    n += 1; b = B.get(m)
    if b and t - b[0] < 20000 and b[1] - b[2] > 0:
        r += 1; left = b[1] - b[2]; print(f"{m:12s} +{(t - b[0]) / 1000:.2f} s before {b[1]} used {b[2]} left {left} new {a} = left + {a - left}")
    B[m] = [t, a, 0]
print("spell", S, "run", R, "applied", n, "refreshes", r)
