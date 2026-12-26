"""The wave's checks: check.py DB UNTIL HEALER_YD DEALER_YD - per party, to second UNTIL of its key: members farther from the fighting tank than the logged ones of
their role (the two limits, from logged_apart.py) for more than 4 s; walks to a dispel, each with the seconds it went on after the aura and after the bar were gone;
creatures outside the pull that a waiting tank or its party met; the rows of the changed rules."""
import sqlite3, sys, json, math, collections as C
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); UN, HY, DY = map(float, sys.argv[2:5])
R = db.execute("select max(run_id) from keystone_run").fetchone()[0]; tot = C.Counter()
print("build", db.execute("select build from run where run_id=?", (R,)).fetchone()[0])
for kid, inst, st, route, lvl in db.execute("select id,instance_id,started_ms,route,level from keystone_run where run_id=? order by route,id", (R,)).fetchall():
    M = {g: (n, r, s) for g, n, r, s in db.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (kid,))}
    T = next(g for g in M if M[g][1] == "tank"); q = ",".join(map(str, M)); P = C.defaultdict(dict); hi = st + UN * 1000
    for t, g, x, y, hp, f in db.execute(f"select t,guid,x,y,hp,flags from member_sample where run_id=? and guid in ({q}) and t between ? and ?", (R, st, hi)):
        P[(t - st) // 500][g] = (x / 100, y / 100, hp, f)
    dead = [((t - st) / 1000, g) for t, g in db.execute(f"select t,guid from damage_taken where run_id=? and guid in ({q}) and killed>0 and t between ? and ? order by t", (R, st, hi))]
    print(f"== {M[T][0]} {route} +{lvl}, to {max(P, default=0) / 2:.0f} s, deaths {[(round(t), M[g][2]) for t, g in dead]}")
    far = C.defaultdict(list); sec = C.Counter()
    for s in sorted(P):
        a = P[s].get(T)
        for g in M:
            b = P[s].get(g)
            if g == T or not a or not b or a[2] <= 0 or b[2] <= 0 or not a[3] & 4: continue
            d = math.dist(a[:2], b[:2]); sec[M[g][1]] += .5 * (d > 40)
            if d <= (HY if M[g][1] == "healer" else DY): continue
            if far[g] and s - far[g][-1][1] <= 2: far[g][-1][1] = s; far[g][-1][2] = max(far[g][-1][2], d)
            else: far[g].append([s, s, d, b[:2], a[:2]])
    print("   seconds over 40 yd from the fighting tank: healer %.0f, dealers %.0f" % (sec["healer"], sec["dps"]))
    for g, v in far.items():
        for a, b, d, at, tk in v:
            if (b - a + 1) / 2 > 4:
                back = [round(t) for t, k in dead if k == g and t <= b / 2 and a / 2 - t < 90]; tot["far after its death" if back else "far"] += 1
                print(f"   FAR {a / 2:.1f}-{b / 2:.1f} s {M[g][1]} {M[g][2]} {d:.0f} yd from ({at[0]:.0f},{at[1]:.0f}) tank ({tk[0]:.0f},{tk[1]:.0f}){' after its death at ' + str(back[-1]) if back else ''}")
    ends = [((t - st) / 1000, g, json.loads(p)) for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({q}) and feature='dispel' and type='ended' and t between ? and ? order by t", (R, st, hi))]
    open_ = {}
    for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({q}) and feature='spacing' and payload like '%\"what\":\"crossing%' and t between ? and ? order by t,id", (R, st, hi)):
        j = json.loads(p); t = (t - st) / 1000
        if j["what"] == "crossing": open_[g] = (t, j); continue
        if g not in open_: continue
        a, o = open_.pop(g); bearer = M[g][0] if o["bearer"] else o["toward"]
        gone = next((e for e, _, k in ends if k["aura"] == o["aura"] and k["target"] == bearer and e >= a), None)
        lost = [(x - st) / 1000 for x, in db.execute(f"select t from member_aura where run_id=? and guid=? and spell=? and what=2 and t between ? and ? order by t", (R, g, o["bar_aura"], st + a * 1000, st + t * 1000))]
        over = t - gone if gone is not None and gone < t else 0; tot["crossings"] += 1; tot["crossings held over 0.5 s after the aura"] += over > .5
        still = sum(.5 for s in range(int(a * 2) + 1, int(t * 2) + 1) if g in P[s] and not P[s][g][3] & 2)
        print(f"   crossing {a:.1f}-{t:.1f} s {M[g][1]} {M[g][2]} ends {j['why']}, {over:.1f} s after the aura, stood {still:.1f} s" + (f", its own bar gone {t - lost[0]:.1f} s before the end" if lost else ""))
    for t, p, x, y in db.execute(f"select t,payload,x,y from event_row where run_id=? and guid=? and feature='pull' and type='engaged' and payload like '%\"in_pack\":false%' and t between ? and ? order by t", (R, T, st, hi)):
        j = json.loads(p); k = (t - st) // 500; was = [P[s][T] for s in range(k - 8, k - 1) if T in P[s]]
        if was and not any(w[3] & 4 for w in was) and math.dist(was[0][:2], was[-1][:2]) < 4 and j.get("spawn_id"):
            tot["joins a waiting tank"] += 1; print(f"   JOINS a waiting tank {(t - st) / 1000:.1f} s {j['name']} {j['spawn_id']} victim {j['victim']}")
    for name, w in (("hold_aside", "feature='pull' and type='hold_aside'"), ("way past", "feature='way' and payload like '%\"result\":\"past\"%'"), ("way gave_up", "feature='way' and payload like '%\"gave_up\"%'"),
                    ("way walked_end", "feature='way' and payload like '%\"walked_end\"%'")):
        r = [f"{(t - st) / 1000:.0f}" for t, in db.execute(f"select t from event_row where run_id=? and guid in ({q}) and {w} and t between ? and ? order by t", (R, st, hi))]; tot[name] += len(r)
        if r: print(f"   {name} {len(r)}: {' '.join(r[:14])}")
print(dict(tot))
