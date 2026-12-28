"""tombwave.py DB KEYLETTER FROM TO: a window of a key on the ridge: who struck which Glacial Tomb when, tombs' ends, casts, places, hits."""
import sqlite3, sys, json, math, collections
db, key, a, b = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
inst = [r[0] for r in c.execute("select distinct instance_id from keystone_run order by 1")][ord(key) - 97]
run, m = c.execute("select id, started_ms from keystone_run where instance_id=? order by id desc limit 1", (inst,)).fetchone()
mem = {g: (n, ro, s) for g, n, ro, s in c.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (run,))}
unit = {i: (low, e, n) for i, low, e, n in c.execute("select id,low,entry,name from unit")}
t0, t1 = m + a * 1000, m + b * 1000
out = []
P = lambda t, s: out.append((t, s))
nm = lambda g: mem.get(g, (str(g),))[0][:8] + "/" + str(mem.get(g, ("", "", "?"))[2])
hits = collections.defaultdict(lambda: [0, 0])
for t, g, sp, tg, am, ab in c.execute("select t,guid,spell,target,amount,absorbed from damage_done where instance_id=? and t between ? and ?", (inst, t0, t1)):
    u = unit.get(tg)
    if u and u[1] == 246591: hits[(int((t - m) // 500), u[0], g)][0] += am; hits[(int((t - m) // 500), u[0], g)][1] = sp
for t, g, tg, am in c.execute("select t,guid,target,original from damage_white where instance_id=? and t between ? and ?", (inst, t0, t1)):
    u = unit.get(tg)
    if u and u[1] == 246591: hits[(int((t - m) // 500), u[0], g)][0] += am or 0
for (s, low, g), (am, sp) in hits.items(): P(m + s * 500 + 250, f"   strike tomb {low} by {nm(g)} {am//1000}k (spell {sp})")
for u, bm, em, rs, x, y, hp in c.execute("select unit,begin_ms,end_ms,reason,begin_x,begin_y,max_hp from creature_combat where instance_id=? and begin_ms between ? and ?", (inst, t0 - 20000, t1)):
    if unit[u][1] == 246591:
        P(bm, f"TOMB {unit[u][0]} at {x:.0f},{y:.0f} hp {hp//1000}k"); P(em or 0, f"TOMB {unit[u][0]} END {rs}")
for t, g, src, sp, k, o, d, r, hp, mx, kl, ow in c.execute("select t,guid,source,spell,kind,outcome,original,health_removed,hp,max_hp,killed,absorbed from damage_taken where instance_id=? and t between ? and ?", (inst, t0, t1)):
    if sp in (1240280, 1241464) or kl or (r and mx and r > .25 * mx): P(t, f"  HIT {nm(g)} spell {sp} {k} by {unit.get(src, ('?','?','?'))[2]} removed {100*(r or 0)/max(mx or 1,1):.0f}% absorbed {ow} hp {hp} {'KILLED' if kl else ''}")
av = [(t, u, x / 100, y / 100, hp / mx) for t, u, x, y, hp, mx in c.execute("select t,unit,x,y,hp,max_hp from creature_sample where instance_id=? and t between ? and ?", (inst, t0 - 1500, t1)) if unit[u][1] == 241869]
last = {}
for t, g, x, y, hp, mx, sp, fl in c.execute("select t,guid,x,y,hp,max_hp,spell,flags from member_sample where instance_id=? and t between ? and ? order by t", (inst, t0, t1)):
    n = min(av, key=lambda q: abs(q[0] - t), default=None)
    if n and g in mem: last.setdefault(t // 1000, []).append((t, f"{nm(g)} {math.hypot(x/100-n[2], y/100-n[3]):.0f}yd {100*hp/max(mx,1):.0f}% f{fl} s{sp or '-'}"))
for k, v in last.items(): P(v[0][0], "  at " + " | ".join(q for _, q in v))
skip = ("posture", "melee_side_facing", "claim", "release", "aura", "entry", "learn_cast", "cone", "leg", "pack_turn", "controller_end", "out_of_melee")
for t, g, tp, pl in c.execute("select t,guid,type,payload from event_row where instance_id=? and t between ? and ?", (inst, t0, t1)):
    j = json.loads(pl)
    if tp == "cast_verified" or (tp in ("root_free", "cast") and "spell" in j): 
        if tp != "cast_verified": P(t, f"  {tp} {nm(g)} {j.get('spell')} {j.get('name') or j.get('spell_name') or ''} -> {j.get('target','')} {j.get('reason','')} {j.get('drivers','')}"[:200])
    elif tp in ("root_wave", "kill_first_kept_off", "died", "external_plan", "external_release", "enemy_cast_begin", "enemy_cast_end", "group_cooldown", "deadly", "landed", "raid_cooldown_cast", "external_wait"): P(t, f"  {tp} {nm(g)} {pl}"[:300])
    elif tp == "hazard": P(t, f"  hazard {nm(g)} " + " ".join(f"{k}={j[k]}" for k in ("what", "spell", "kind", "cast_left_ms", "path_yd", "to_yd", "ordered", "why") if k in j))
    elif tp == "order" and j.get("kind") != "place" and j.get("state") in ("issued", "cancelled", "refused", "expired", "fired") and (j.get("target_entry") == 246591 and j["state"] != "fired" or j.get("kind") not in ("target", "blow")): P(t, f"  order {j['state']} {j['kind']} {nm(g)} {j.get('spell_name')} tgt {j.get('target_guid')} {j.get('role','')} rate {j.get('need_rate','')} share {j.get('share','')} {j.get('reason')}")
    elif tp == "defensive": P(t, f"  defensive {nm(g)} {j.get('spell_name')} proj {j.get('projection_pct',0):.0f} {j.get('drivers')} "[:220])
for t, s in sorted(out, key=lambda q: q[0]): print(f"{(t-m)/1000:.1f} {s}")
