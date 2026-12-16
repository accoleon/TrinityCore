#!/usr/bin/env python3
"""Deadly Venom 1297338 ticks per pull: per role, per bot, and per venom episode (a bot's ticks less than 2.5 s apart)
the move events in the 4 s before the episode's first tick (what put the bot in the venom).
usage: venom_ticks.py SQLITE ENCOUNTER_ID [--episodes]"""
import json, sqlite3, sys
from collections import Counter, defaultdict

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
enc = int(sys.argv[2])
show = "--episodes" in sys.argv
o, e, inst = db.execute("select opened_ms, ended_ms, instance_id from encounter where id=?", (enc,)).fetchone()
players = {g: (n, r, s) for g, n, r, s in db.execute("select guid, name, role, spec from encounter_player where encounter=?", (enc,))}
ticks = defaultdict(list)
for t, g, x, y, z, p in db.execute("select t,guid,x,y,z,payload from event where subsystem='Combat' and feature='damage' and type='taken'"
                                   " and t between ? and ? and payload like '%\"spell\":1297338,%'", (o, e)):
    if g in players:
        ticks[g].append((t, x, y, z, json.loads(p)))
MOVE = [("Movement", "owner", "claim"), ("Combat", "encounter", "move"), ("Hazard", "liquid", "step_out"), ("Hazard", "liquid", "clear"),
        ("Combat", "spacing", "posture"), ("Group", "pull", "melee_gate"), ("Combat", "avoid", "hazard"), ("Combat", "encounter", "stand"),
        ("Combat", "spacing", "step_aside"), ("Combat", "encounter", "soak"), ("Combat", "encounter", "slam_soak")]
def label(sub, feat, typ, p):
    for k in ("owner", "why", "what", "kind", "outcome"):
        if k in p:
            extra = p.get("caller") or p.get("reason") or ""
            return f"{feat}.{typ}:{p[k]}" + (f"/{extra}" if extra else "")
    return f"{feat}.{typ}"
by_role = Counter(); by_bot = Counter(); causes = Counter()
for g, ts in ticks.items():
    n, r, s = players[g]
    by_role[r] += len(ts); by_bot[(n, r)] += len(ts)
    eps, cur = [], []
    for tk in ts:
        if cur and tk[0] - cur[-1][0] > 2500:
            eps.append(cur); cur = []
        cur.append(tk)
    if cur: eps.append(cur)
    for ep in eps:
        t0 = ep[0][0]
        rows = db.execute("select t,subsystem,feature,type,x,y,payload from event where guid=? and t between ? and ? and ("
                          + " or ".join("(subsystem=? and feature=? and type=?)" for _ in MOVE) + ") order by t",
                          (g, t0 - 4000, t0, *[v for m in MOVE for v in m])).fetchall()
        labs = [label(sub, f, ty, json.loads(p)) for _, sub, f, ty, _, _, p in rows]
        last = labs[-1] if labs else "none"
        causes[(r, last)] += len(ep)
        if show:
            print(f"{(t0-o)/1000:6.1f}s {n:13s} {r:6s} ticks {len(ep):3d} at ({ep[0][1]:.1f},{ep[0][2]:.1f},{ep[0][3]:.1f}) <- "
                  + " | ".join(f"{(t-o)/1000:.1f}:{l}" for (t, *_), l in zip(rows[-6:], labs[-6:])))
dur = (e - o) / 1000
print(f"encounter {enc} instance {inst} {dur:.1f} s: Deadly Venom ticks {sum(by_role.values())}, per role {dict(by_role)}")
print("per bot:", ", ".join(f"{n}({r}) {c}" for (n, r), c in by_bot.most_common()))
print("ticks by the last move event before the episode:")
for (r, l), c in causes.most_common(25):
    print(f"  {c:4d}  {r:6s} {l}")
