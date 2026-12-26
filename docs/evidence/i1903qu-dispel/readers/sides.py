#!/usr/bin/env python3
"""sides.py DB:RUN ... - the Winter Squall's fight in ours: each member's seconds inside its cloud (1309964 ticks), healer and member on two sides, and every
second of a deadly aura while they were, with both distances to the Squall (the cloud reaches 10 yd and the member's size)."""
import sys, json, sqlite3, collections, statistics as st
AT, R = 1309964, 10.0
allp = []; aur = []
for arg in [a for a in sys.argv[1:] if a != '-v']:
    p, run = arg.rsplit(':', 1); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    for ks, i, s, rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id', (run,)).fetchall():
        M = {g: (n, ro) for g, n, ro in c.execute('select guid,name,role from keystone_member where keystone_run=?', (ks,))}
        h = next(g for g in M if M[g][1] == 'healer')
        q = [u for u, in c.execute("select id from unit where entry=250478 and id in (select unit from creature_combat where run_id=? and instance_id=?)", (run, i))]
        if not q: continue
        f = c.execute(f"select min(begin_ms),max(coalesce(end_ms,begin_ms)) from creature_combat where run_id=? and instance_id=? and unit in ({','.join(map(str,q))})", (run, i)).fetchone()
        Q = c.execute(f"select t,x/100.0,y/100.0 from creature_sample where instance_id=? and unit in ({','.join(map(str,q))}) and t between ? and ? order by t", (i, f[0], f[1])).fetchall()
        P = {g: c.execute('select t,x/100.0,y/100.0,hp from member_sample where guid=? and t between ? and ? order by t', (g, f[0]-1000, f[1]+1000)).fetchall() for g in M}
        def near(L, t):
            import bisect
            k = bisect.bisect(L, (t,)); return min((L[j] for j in (k-1, k) if 0 <= j < len(L)), key=lambda z: abs(z[0]-t), default=None)
        D = {g: {} for g in M}
        for t, x, y in Q:
            for g in M:
                m = near(P[g], t)
                if m and abs(m[0]-t) < 800 and m[3]: D[g][t] = ((m[1]-x)**2+(m[2]-y)**2)**.5
        step = (f[1]-f[0])/1000/max(1, len(Q))
        ins = lambda g, t: D[g].get(t, 99) <= R+.5
        line = []
        for g in M:
            two = sum(ins(g, t) != ins(h, t) for t in D[g] if t in D[h])*step if g != h else 0
            if g != h: allp.append(two)
            line.append(f"{M[g][0]}({M[g][1]}) in {sum(ins(g,t) for t in D[g])*step:.0f}"+(f" apart {two:.0f}" if g != h else ''))
        print(f"{p.split('/')[-1][:2]} {rt[-8:]} i{i}: Squall {(f[0]-s)/1000:.0f}-{(f[1]-s)/1000:.0f} s:", '; '.join(line))
        A = [(t, json.loads(pl)) for t, pl in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended') and t between ? and ? order by id", (run, i, f[0]-10000, f[1]+10000))]
        op = {}
        for t, d in A:
            if 'applied_ms' in d and 'duration_ms' in d: op[d['app']] = (t, d)
            elif d['app'] in op:
                t0, d0 = op.pop(d['app']); g = d0['target_guid']
                if d0['aura'] not in (1239860, 1235549) or g == h or g not in M: continue
                ts = [u for u in D[g] if t0 <= u <= t and u in D[h]]; two = [u for u in ts if ins(g, u) != ins(h, u)]
                if two:
                    aur.append((len(two)*step, (t-t0)/1000))
                    print(f"     {(t0-s)/1000:.1f} s {d0['aura_name']} on {M[g][0]} stood {(t-t0)/1000:.1f} s {d['why']}, apart {len(two)*step:.1f} s; to the Squall bearer/healer:", ' '.join(f"{(u-t0)/1000:.1f}:{D[g][u]:.0f}/{D[h][u]:.0f}" for u in ts[:14]))
print('pairs', len(allp), 'apart median %.1f p90 %.1f max %.1f s' % (st.median(allp), sorted(allp)[int(.9*len(allp))], max(allp))); print('auras while apart', len(aur))
