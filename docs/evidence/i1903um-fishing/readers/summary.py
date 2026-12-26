"""summary.py ARCHIVE: per key the second gather's end, the first blow on the next route pull, the sixth offering's use, the last one placed, the boss, the deaths before second CUT,
and how the salmon pool 11000498 was taken."""
from common import *
import statistics as S
T = {}
print("key route cleared next_pull sixth_offering last_placed boss deaths pool_11000498")
for k, (label, run, inst, start, end) in KEYS.items():
    boss = boss_at(k); r = ROUTE[k]
    uses = [(sec(k, t), p) for t, _, p in rows(k, "gate", "use", hi=boss) if p.get("result") == "used"]
    got = sorted(s for s, p in uses if p["use_entry"] != 245821); put = [s for s, p in uses if p["use_entry"] == 245821]
    second = {"log-22980036": 16100, "blood": 1060, "log-23351536": 10100}[r]
    g = [t for t, _, p in rows(k, "pull", "chain", hi=boss) if p.get("chain") == second and p.get("result") == "gathered"]
    done = next((t for t, _, p in rows(k, "pull", "pull", hi=boss) if g and p.get("result") == "cleared" and t > g[-1]), None)
    if not boss or not done or not put: print(label, r, f"boss {sec(k, boss):.0f}" if boss else "no boss", "offerings", len(got), "deaths", len(rows(k, "death", "died"))); continue
    nxt = [t for t, _, p in rows(k, "pull", "engaged", done, boss) if p.get("entry") != 241812]
    pool = [f"{s:.0f} s, {p['summary']}" for s, p in uses if p["spawn"] == 11000498]
    v = (sec(k, done), sec(k, nxt[0]) if nxt else 0, got[5] if len(got) > 5 else 0, max(put), sec(k, boss)); T.setdefault(r, []).append(v)
    print(label, r, *(f"{x:.0f}" for x in v), len(rows(k, "death", "died")), pool[0] if pool else "-")
for r, v in T.items(): print("median", r, *(f"{S.median(x):.0f}" for x in zip(*v)))
