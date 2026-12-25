"""Members over 8 yd from the party's middle at the landing of a prison, by role, specialization and the order that has them: away.py DB RUN [list].
The middle is the median place. The order is the first that holds: the tank away on a draw, a held movement claim, the last stand walk's reason, else its posture."""
import sys, json, math, bisect, sqlite3, collections as C, statistics as S
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
SPEC = {65: 'Holy Paladin', 268: 'Brewmaster', 104: 'Guardian', 71: 'Arms', 62: 'Arcane', 261: 'Subtlety', 266: 'Demonology', 263: 'Enhancement', 257: 'Holy Priest', 264: 'Resto Shaman', 250: 'Blood', 262: 'Elemental', 258: 'Shadow', 255: 'Survival', 66: 'Prot Paladin'}
RANGED = {62, 266, 262, 258}
N = C.Counter(); away = C.Counter(); why = C.defaultdict(C.Counter); cnt = C.Counter(); L = []
for ki, inst in d.execute('select id,instance_id from keystone_run where run_id=? order by 2', (run,)).fetchall():
    M = {g: (ro, s, n) for g, ro, s, n in d.execute('select guid,role,spec,name from keystone_member where keystone_run=?', (ki,))}
    P = {g: d.execute('select t,x/100.0,y/100.0,target from member_sample where run_id=? and instance_id=? and guid=? order by t', (run, inst, g)).fetchall() for g in M}
    T = {g: [x[0] for x in v] for g, v in P.items()}
    J = d.execute('select t,x/100.0,y/100.0 from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241869 order by t', (run, inst)).fetchall(); JT = [x[0] for x in J]
    W = []
    for b, in d.execute('select c.begin_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 order by 1', (run, inst)):
        if not W or b - W[-1] > 6000: W.append(b)
    cl = C.defaultdict(list); st = C.defaultdict(list); pw = []
    for t, g, ty, p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in ('claim','release','posture','order')", (run, inst)):
        if g not in M: continue
        if ty == 'order':
            if '"pull_walk"' in p: pw.append((t, json.loads(p)['state']))
            continue
        j = json.loads(p)
        if ty in ('claim', 'release'): cl[g].append((t, ty, j['owner'], j['caller']))
        elif j['what'] in ('dps_spot', 'healer_spot'): st[g].append((t, j['reason'], j['lost']))
    for w in W:
        at = {}
        for g in M:
            i = min(len(P[g]) - 1, bisect.bisect_left(T[g], w)); at[g] = P[g][i][1:]
        cx, cy = S.median(a[0] for a in at.values()), S.median(a[1] for a in at.values())
        i = min(len(J) - 1, bisect.bisect_left(JT, w)); jail = J[i][1:]
        tank = next(g for g in M if M[g][0] == 'tank')
        for g, (ro, s, n) in M.items():
            r = 'ranged' if s in RANGED else 'melee' if ro == 'dps' else ro
            N[r, SPEC.get(s, s)] += 1; y = math.hypot(at[g][0] - cx, at[g][1] - cy)
            if y <= 8: continue
            c = [x for x in cl[g] if x[0] <= w][-1:]; k = [x for x in st[g] if w - 25000 <= x[0] <= w][-1:]
            jy = math.dist(at[g][:2], jail)
            tj = math.dist(at[tank][:2], jail)
            if c and c[0][1] == 'claim' and w - c[0][0] < 3000 and c[0][2] != 'stand': o = 'claim ' + c[0][2] + ' ' + c[0][3]
            elif k and k[0][1] == 'in_strike': o = 'stand out of the strike'
            elif r in ('ranged', 'healer') and 12 < jy <= 24: o = 'kept a stand outside the strike'
            elif k: o = 'stand: ' + k[0][1] + ' of ' + k[0][2]
            elif r in ('melee', 'tank') and jy > 12: o = 'at a target off the jailer'
            elif jy > 24: o = 'far from the jailer, no order'
            else: o = 'at the jailer, party elsewhere'
            away[r, SPEC.get(s, s)] += 1; why[r][o] += 1; cnt[o] += 1
            L.append((inst, w, n, r, round(y), round(jy), round(tj), o))
print('member-waves', sum(N.values()), 'over 8 yd from the middle', sum(away.values()))
for k in sorted(N): print('  %-7s %-14s %3d of %3d  %3.0f%%' % (*k, away[k], N[k], 100 * away[k] / N[k]))
for r in why: print(r, sum(why[r].values())); [print('   %3d  %s' % (v, o)) for o, v in why[r].most_common(12)]
if len(sys.argv) > 3: [print(*x) for x in L]
