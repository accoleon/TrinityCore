"""Who holds or leads a member that is over 40 yd from its fighting tank: owners.py DB [--trace] - per stretch of more than 3 s (the healer, or a damage dealer with
a creature on it) what kept the member's feet each half second, and the sum over all parties."""
import sqlite3, sys, math, json, bisect, collections as C
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); TRACE = "--trace" in sys.argv
RUN = db.execute("select max(run_id) from keystone_run").fetchone()[0]
UN = {i: (low, e, n) for i, low, e, n in db.execute("select id,low,entry,name from unit")}
total, parts, bygroup = C.Counter(), C.defaultdict(set), C.Counter()
for kid, inst, st, route, level in db.execute("select id,instance_id,started_ms,route,level from keystone_run where run_id=?", (RUN,)).fetchall():
    M = {g: (n, r, s) for g, n, r, s in db.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (kid,))}
    T = next(g for g in M if M[g][1] == "tank"); q = ",".join(map(str, M))
    S = C.defaultdict(list)
    for r in db.execute(f"select guid,t,x,y,hp,flags,target from member_sample where run_id=? and guid in ({q}) and t>=? order by t", (RUN, st)):
        S[r[0]].append((r[1], r[2] / 100, r[3] / 100, r[4], r[5], r[6]))
    TT = [s[0] for s in S[T]]
    struck = C.defaultdict(list)
    for t, tg in db.execute("select t,target from creature_sample where run_id=? and instance_id=? and target is not null and hp>0 order by t", (RUN, inst)):
        struck[tg if tg in M else UN.get(tg, (0,))[0]].append(t)
    E = C.defaultdict(list)
    for g, t, f, ty, p in db.execute(f"""select guid,t,feature,type,payload from event_row where run_id=? and guid in ({q}) and t>=? and
        ((feature='owner') or (feature='way' and type='round') or (feature='avoid') or feature='shelter' or (feature='pull' and type in('chain','stand_reason'))
         or (feature='target' and type in('assist','attack','decision','strike_walk')) or (feature='recovery') or (feature='run' and type='recovery')) order by t,id""", (RUN, st)):
        E[g].append((t, f, ty, json.loads(p)))
    for g in M:
        if g == T: continue
        far = []
        for t, x, y, hp, fl, tg in S[g]:
            i = min(range(max(0, (k := bisect.bisect(TT, t)) - 1), min(len(TT), k + 1)), key=lambda j: abs(TT[j] - t), default=None)
            if i is None or abs(TT[i] - t) > 1500 or hp <= 0: continue
            tk = S[T][i]
            if tk[3] <= 0 or not tk[4] & 4: continue
            yd = math.dist((x, y), tk[1:3])
            on = (k := bisect.bisect(struck[g], t + 600)) and struck[g][k - 1] >= t - 1200
            if yd <= 40 or (M[g][1] != "healer" and not on): continue
            if far and t - far[-1][-1][0] <= 1600: far[-1].append((t, yd, fl, x, y, tk[1], tk[2]))
            else: far.append([(t, yd, fl, x, y, tk[1], tk[2])])
        ev = E[g]; et = [e[0] for e in ev]
        for run in far:
            if run[-1][0] - run[0][0] < 3000: continue
            kinds = C.Counter()
            for n, (t, yd, fl, *_) in enumerate(run):
                dt = (run[n + 1][0] - t if n + 1 < len(run) else 500) / 1000
                owner = way = hold = shelter = member = None
                for e in ev[max(0, bisect.bisect(et, t - 30000)):bisect.bisect(et, t)]:
                    p = e[3]
                    if e[1] == "owner":
                        if e[2] == "claim": owner = p["owner"] + ":" + p.get("caller", "")
                        elif e[2] == "release": owner = None
                    elif e[1] == "way": way = None if p["result"] in ("clear", "gave_up", "attacked", "too_long", "narrow", "walks_on", "into", "landed", "target_gone", "errand", "moved", "rests", "walked_end", "concealed") else p["result"]
                    elif e[1] == "avoid": hold = (p.get("caller", ""), t - e[0]) if p.get("what") == "walk_hold" else None
                    elif e[1] == "shelter": shelter = (e[2], p.get("result") or p.get("phase"), e[0])
                    elif e[1] == "pull" and p.get("result") == "member_wait": member = p.get("at", "") + "/" + p.get("why", "")
                moving = bool(fl & 2)
                key = ("way:" + way if way else "ground:" + hold[0] if hold and not moving else "owner:" + owner if owner else
                       "shelter" if shelter and t - shelter[2] < 12000 and not moving and shelter[0] == "hold" else "chain:" + member if member else "none") + (" walks" if moving else " stands")
                kinds[key] += dt
            a, b = (run[0][0] - st) / 1000, (run[-1][0] - st) / 1000
            for k, v in kinds.items(): total[k] += v; parts[k].add(M[T][0]); bygroup[(M[g][1] == "healer", k)] += v
            r0, r1 = run[0], max(run, key=lambda r: r[1])
            print(f"{M[T][0]:12} {M[g][1][:6]:6} {M[g][2]:4} {a:6.1f}-{b:6.1f} s  {run[0][1]:.0f}->{r1[1]:.0f}->{run[-1][1]:.0f} yd  at ({r1[3]:.0f},{r1[4]:.0f}) tank ({r1[5]:.0f},{r1[6]:.0f})  " + ", ".join(f"{k} {v:.1f}" for k, v in kinds.most_common(4)))
            if TRACE:
                for e in ev[bisect.bisect(et, run[0][0] - 6000):bisect.bisect(et, run[-1][0] + 500)]:
                    print(f"      {(e[0] - st) / 1000:7.1f} {e[1]}.{e[2]} " + json.dumps({k: v for k, v in e[3].items() if k not in ("group", "instance_id")})[:330])
print("\nseconds by owner (parties)")
for k, v in total.most_common(): print(f"{v:7.1f} s  {len(parts[k])}  healer {bygroup[(True, k)]:6.1f}  dealers {bygroup[(False, k)]:6.1f}  {k}")
