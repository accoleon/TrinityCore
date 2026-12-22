"""feral_bellows.py DB RUN [NAMEPREFIX]: per first pull and bellow the member's auras at the hit, health before, bellow hits, casts/orders from -4 to +4 s."""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); who = sys.argv[3] if len(sys.argv) > 3 else "Tufl"; nm = dict(c.execute("select guid,name from bot")); seen = set()
for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; s = nm[g[0]][-2:]
    if s in seen: continue
    seen.add(s); q = ",".join(map(str, g)); b = []; f = next(x for x in g if nm[x].startswith(who))
    for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
        if not b or t - b[-1] > 15000: b.append(t)
    ev = [(t, y, json.loads(p)) for t, y, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('taken','cast_verified','aura','order','died','cast') order by t,id", (run, f, o, z))]
    dead = [round((t - o) / 1000, 1) for t, y, p in ev if y == "died"]
    print("==", s, "dead", dead)
    for i, t in enumerate(b, 1):
        if dead and dead[0] * 1000 + o < t - 500: break
        hit = [p for tt, y, p in ev if y == "taken" and abs(tt - t) < 600 and p.get("spell") in (1235125, 1234681)]
        acts = [f"{p.get('spell_name') or p.get('spell')}{(tt - t) / 1000:+.1f}" for tt, y, p in ev if y == "cast_verified" and -4000 <= tt - t <= 4000]
        print(" ", i, "hit", [{k: v for k, v in p.items() if k in ("amount", "damage", "absorbed", "health", "hp", "max", "max_health", "hp_after", "health_after", "original")} for p in hit][:1], " ".join(acts))
