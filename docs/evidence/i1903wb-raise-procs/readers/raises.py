"""Every battle resurrection a member of a keystone party accepted: its health as it stood up, the wait before it, what lay over it, and its death after;
then the requests of battle resurrections nobody answered. raises.py EVENTS.sqlite"""
import json, sqlite3, statistics, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
waits, early, n = [], 0, 0
for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
    M = dict(c.execute("select guid,name from keystone_member where keystone_run=?", (k,)))
    ev = [(t, g, ty, json.loads(p)) for t, g, ty, p in c.execute(
        f"select t,guid,type,payload from event_row where guid in ({','.join(map(str, M))}) and t>=? and feature='death' order by t", (st,))]
    for t, g, ty, d in ev:
        if ty != "resurrection_answer" or not d.get("battle_res") or d.get("what") != "accepted":
            continue
        died = next((x for x in ev if x[1] == g and x[0] > t and x[2] == "died"), None)
        hp = c.execute("select hp*100.0/max_hp from member_sample where guid=? and t>=? and hp>0 order by t limit 1", (g, t)).fetchone()
        w = next((x[3] for x in ev if x[1] == g and x[2] == "resurrection_waited" and abs(x[0] - t) < 1500), None)
        after = (died[0] - t) / 1000 if died else None
        waits.append(w["ms"] / 1000 if w else 0.0)
        n += 1
        early += after is not None and after <= 3
        print(M[g], round((t - st) / 1000, 1), "health", hp and round(hp[0]), "%", "wait", waits[-1], w and {q: w.get(q) for q in ("over", "over_spell", "loose")}, "dies after", after,
              died and {q: died[3].get(q) for q in ("spell", "spell_name", "killer_name") if after and after < 10})
print("accepted", n, "died within 3 s", early, "waits: median", statistics.median(waits) if waits else None, "max", max(waits, default=None))
