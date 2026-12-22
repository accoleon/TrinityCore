#!/usr/bin/env python3
"""ready_at_pull.py DB RUN: which cooldowns would be ready at each first Hoardmonger pull of a real key: the last press before it against the recovery."""
import collections, json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); nm = dict(c.execute("select guid,name from bot"))
RC = {108280: ("Healing Tide Totem", 120), 98008: ("Spirit Link Totem", 180), 97462: ("Rallying Cry", 180), 61336: ("Survival Instincts", 180), 22812: ("Barkskin", 60), 118038: ("Die by the Sword", 120), 108271: ("Astral Shift", 120), 5277: ("Evasion", 120), 1966: ("Feint", 15), 31224: ("Cloak of Shadows", 120)}
last = collections.defaultdict(list)
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='controller' and type='order' and payload like '%\"state\":\"fired\"%' and (payload like '%\"kind\":\"cooldown\"%' or payload like '%\"kind\":\"defensive\"%')", (run,)):
    j = json.loads(p)
    if j["spell"] in RC: last[g, j["spell"]].append(t)
for t, g, f, p in c.execute("select t,guid,feature,payload from event where run_id=? and feature='cooldown' and type='cast'", (run,)):
    j = json.loads(p); s = int(j.get("spell") or 0)
    if s in RC: last[g, s].append(t)
seen = set(); ready = collections.Counter(); total = collections.Counter(); left = collections.defaultdict(list)
for enc, o in c.execute("select id,opened_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    who = [g for g, in c.execute("select guid from encounter_player where encounter=?", (enc,))]
    if not who or who[0] in seen: continue
    seen.update(who)
    for g in who:
        for (b, s), ts in last.items():
            if b != g: continue
            before = [t for t in ts if t < o - 500]; total[s] += 1; wait = RC[s][1] - (o - max(before)) / 1000 if before else 0
            ready[s] += wait <= 0
            if wait > 0: left[s].append(round(wait))
print(f"{len(seen) // 5} first pulls")
for s, n in total.most_common(): print(f"  {RC[s][0]:20} ready at the pull {ready[s]} of {n}; seconds left where not: {sorted(left[s])}")
