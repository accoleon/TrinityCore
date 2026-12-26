"""Every touch of an Echo in unpacked archives and what led to it: touches.py DIR... (each with set.sqlite and Server.log)"""
import sqlite3, sys, re, json, math, collections as C, bisect
SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elem", 261: "Subt"}
tot = C.Counter(); why = C.Counter()
for d in sys.argv[1:]:
    c = sqlite3.connect(f"file:{d}/set.sqlite?mode=ro", uri=True)
    log = [(int(m[1]), int(m[2]), m[3]) for m in (re.match(r"INFO \[(\d+)\] i(\d+) (.*)", l) for l in open(f"{d}/Server.log", errors="replace")) if m]
    for eid, run, inst, op, en, res in c.execute("select id,run_id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=3209 order by opened_ms").fetchall():
        eng = [t for t, i, x in log if i == inst and "engaged by" in x and "Nalorakk" in x]
        k = c.execute("select id,started_ms from keystone_run where run_id=? and instance_id=?", (run, inst)).fetchone()
        n = c.execute("select count(*) from encounter where encounter_id=3209 and run_id=? and instance_id=? and opened_ms<?", (run, inst, op)).fetchone()[0]
        if n >= len(eng): continue
        off = op - eng[n]; mem = {nm: (g, SP.get(s, s)) for g, nm, s in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (k[0],))}
        tot["fights"] += 1; tot["s"] += (en - op) / 1000; tot[res] += 1
        E = {}; last = {}; onsl = 0; lines = []
        for t, i, x in log:
            if i != inst or not op - 1000 <= t + off <= en + 1000: continue
            t = (t + off - op) / 1000
            m = re.search(r"mark expires on (\w+) at \(([-\d.]+), ([-\d.]+)\).*247301-(\w+)", x)
            if m: E[m[4]] = (float(m[2]), float(m[3]), t, m[1])
            m = re.search(r"247301-(\w+) vanishes", x)
            if m: E.pop(m[1], None)
            if "final hit" in x: onsl = t
            m = re.search(r"247301-(\w+): Spectral Slash 1255577 on (\w+) at ([\d.]+)", x)
            if not m: continue
            g, sp = mem.get(m[2], (0, "?")); e = E.get(m[1], (0, 0, 0, "?")); T = op + t * 1000
            ev = c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and (feature in ('avoid','knockback','encounter') or type in ('move_ability','moving_cast','cast_verified') or feature='mover')", (g, T - 3000, T + 5)).fetchall()
            pos = c.execute("select t,x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1", (g, T)).fetchone()
            walk = None; esc = None
            for et, f, ty, p in ev:
                j = json.loads(p); w = j.get("what", "")
                if f == "avoid" and w.startswith("walk_"): walk = (round((et - T) / 1000, 2), w, j.get("caller"), "meets %s exit %s" % (round(j.get("meets_yd", -1), 1), round(j.get("exit_yd", -1), 1)))
                if w == "ground" and j.get("reach_entry") == 247301: esc = round((et - T) / 1000, 2)
            prev = last.get(m[2], -99); own = e[3] == m[2]; standing = float(m[3]) < 1.0
            cl = ("stands on its own Echo since the drop" if own and t - e[2] < 2.6 and standing else "stands on another's Echo since its drop" if t - e[2] < 2.6 and standing else
                  "thrown on by the touch before" if t - prev < 1.3 else "after the Onslaught's throw" if 0 <= t - onsl < 3 else
                  "crossing walk" if walk and walk[1] == "walk_cross" else "escape from another Echo" if esc is not None else "other")
            why[cl] += 1; tot["touches"] += 1; tot[sp] += 1
            near = sorted(round(math.dist(e[:2], v[:2]), 1) for q, v in E.items() if q != m[1])[:3]
            dead = c.execute("select count(*) from event_row where guid=? and feature='death' and type='died' and t between ? and ?", (g, T, T + 13000)).fetchone()[0]
            low = c.execute("select min(1.0*hp/max_hp) from member_sample where guid=? and t between ? and ? and max_hp>0", (g, T, T + 13000)).fetchone()[0]
            dm = c.execute("select count(*),sum(health_removed+absorbed) from damage_taken where guid=? and spell=1255577 and t between ? and ?", (g, T - 50, T + 13000)).fetchone()
            print(f"{d.split('/')[-1][:7]} i{inst:<2} {t:6.1f} {sp:5} at {m[3]} yd, Echo {t - e[2]:5.1f} s old {'own' if own else 'of ' + mem.get(e[3], (0, '?'))[1]:8} next Echoes {near} | {cl} | walk {walk} esc {esc} | ticks {dm[0]} sum {(dm[1] or 0) / 1e6:.2f}M low {100 * (low or 0):.0f}%{' DIED' if dead else ''}")
            last[m[2]] = t
print(dict(tot)); print(why.most_common()); print("touches a fight %.2f, a member and minute %.3f" % (tot["touches"] / tot["fights"], tot["touches"] / (tot["s"] / 60 * 5)))
