"""The counted window of each party of a wave: windows.py DB [ENTRANCE_UNTIL] - a party from the entrance to second 400, one staged at the ridge to Sentinel of
Winter's pull. Per party: the healer's stretches over 40 yd from the fighting tank, deaths, seconds out of combat, the ridge pulls; then how often each rule acted."""
import sqlite3, sys, math, json, collections as C
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); ENT = float(sys.argv[2]) if len(sys.argv) > 2 else 400
RUN = db.execute("select max(run_id) from keystone_run").fetchone()[0]
UN = {i: n for i, n in db.execute("select id,name from unit")}
ok = clean = reach = parties = 0
for kid, inst, st, route in db.execute("select id,instance_id,started_ms,route from keystone_run where run_id=?", (RUN,)).fetchall():
    if route != "blood": continue
    M = {g: (n, r, s) for g, n, r, s in db.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (kid,))}
    T = next(g for g in M if M[g][1] == "tank"); H = next(g for g in M if M[g][1] == "healer"); q = ",".join(map(str, M))
    entrance = db.execute("select x/100 from member_sample where run_id=? and guid=? and t>=? order by t limit 1", (RUN, T, st)).fetchone()[0] > 4400
    boss = [b for b, n in ((b, UN[u]) for b, u in db.execute("select begin_ms,unit from creature_combat where run_id=? and instance_id=? and boss=1 and begin_ms>=? order by begin_ms", (RUN, inst, st))) if n == "Sentinel of Winter"]
    until = ENT if entrance else (boss[0] - st) / 1000 if boss else 600
    P = C.defaultdict(dict)
    for t, g, x, y, hp, f in db.execute(f"select t,guid,x,y,hp,flags from member_sample where run_id=? and guid in ({q}) and t between ? and ?", (RUN, st, st + int(until * 1000))): P[(t - st) // 500][g] = (x / 100, y / 100, hp, f)
    far = []
    for s in sorted(P):
        a, b = P[s].get(T), P[s].get(H)
        if a and b and a[2] > 0 and b[2] > 0 and a[3] & 4 and (yd := math.dist(a[:2], b[:2])) > 40:
            if far and s - far[-1][1] <= 2: far[-1][1] = s; far[-1][2] = max(far[-1][2], yd)
            else: far.append([s, s, yd])
    long = [(a / 2, b / 2 + .5, yd) for a, b, yd in far if (b - a + 1) / 2 > 3]
    calm = sum(1 for s in P if not any(v[3] & 4 for v in P[s].values())) / 2
    deaths = []
    for t, g, src, sp in db.execute(f"select t,guid,source,spell from damage_taken where run_id=? and guid in ({q}) and killed>0 and t between ? and ? order by t", (RUN, st, st + int(until * 1000))):
        k = (t - st) // 500; yd = next((math.dist(P[j][g][:2], P[j][H][:2]) for j in range(k, k - 5, -1) if g in P[j] and H in P[j]), -1)
        deaths.append(f"{(t - st) / 1000:.1f} s {M[g][1]} {M[g][2]} by {UN.get(src)} {sp}, {yd:.0f} yd from the healer")
    parties += 1; ok += not long; clean += not deaths; reach += not deaths or float(deaths[0].split(", ")[1].split()[0]) <= 40
    ridge = [(b - st) / 1000 for b, in db.execute("select begin_ms from creature_combat where run_id=? and instance_id=? and boss=0 and begin_ms>=? and begin_x between 4380 and 4530 and begin_y between -5550 and -5320 order by 1", (RUN, inst, st)) if entrance is False and (b - st) / 1000 < until]
    print(f"{M[T][0]:12} {'entrance' if entrance else 'ridge'} to {until:.0f} s: far {'; '.join(f'{a:.0f}-{b:.0f} s {yd:.0f} yd' for a, b, yd in long) or 'never'} | deaths {'; '.join(deaths) or 'none'} | out of combat {calm:.0f} s" + (f" | ridge {ridge[0]:.0f}-{ridge[-1]:.0f} s" if ridge else ""))
print(f"healer in reach {ok}/{parties}, no death {clean}/{parties}, no first death over 40 yd from the healer {reach}/{parties}")
for name, where in (("healer turned back to the puller", "feature='pull' and type='chain' and payload like '%healer_reach%'"),
    ("target left or refused: out of the party's reach", "type='assist' and payload like '%out of the party%reach%'"), ("gate errands of the healer", f"feature='gate' and type='errand' and guid in (select guid from keystone_member where role='healer')"),
    ("tank to the healer's shelter", "feature='shelter' and payload like '%\"via\":\"healer\"%'"), ("shared shelter", "feature='shelter' and type='target' and payload like '%\"via\":\"shared\"%'"),
    ("beyond_healer refusals (gap closer or interrupt)", "payload like '%beyond_healer%'"), ("members wait to run back", "feature='recovery' and payload like '%members_%'")):
    n = db.execute(f"select count(*), count(distinct instance_id) from event_row where run_id=? and {where}", (RUN,)).fetchone(); print(f"{name}: {n[0]} rows, {n[1]} parties")
