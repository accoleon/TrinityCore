"""bellow.py NAME=ARCHIVE.sqlite ... - The Hoardmonger's bellows in our archives: per strike the healer's Holy Word: Serenity, the healing of the party in the 8 s after,
each member's lowest health in 9 s; per fight its length, its deaths and whether it was a kill. `heal_done.target` is a row of `unit`, whose `low` is the member's guid."""
import sqlite3, sys, statistics as S, collections as C, json
SP = (1235125, 1234681); SER = 2050; BOSS = 241812
def med(x): return S.median(x) if x else float('nan')
verbose = '-v' in sys.argv
for arg in [a for a in sys.argv[1:] if '=' in a]:
    name, path = arg.split('=', 1)
    c = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    R = c.execute('select max(run_id) from keystone_run').fetchone()[0]
    low = dict(c.execute('select id,low from unit where entry=0')); unit = C.defaultdict(list)
    for i, l in low.items(): unit[l].append(i)
    T = C.defaultdict(lambda: C.defaultdict(list))
    for kid, inst, st, route in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?', (R,)).fetchall():
        M = {g: (n, r) for g, n, r in c.execute('select guid,name,role from keystone_member where keystone_run=?', (kid,))}
        H = next(g for g in M if M[g][1] == 'healer'); q = ','.join(map(str, M)); uq = ','.join(str(u) for g in M for u in unit[g])
        for b, e, by in c.execute('select begin_ms,end_ms,end_by from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and u.entry=? order by begin_ms', (R, inst, BOSS)).fetchall():
            t = T[route]; end = e or b + 400000
            t['fights'].append((end - b) / 1000 if by == 'killed' else None)
            dead = c.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({q}) and feature='death' and type='died' and t between ? and ? order by t", (R, b, end + 3000)).fetchall()
            t['dead'].append(len(dead)); t['wipe'].append(len({d[1] for d in dead}) >= 4)
            hits = c.execute(f"select t,guid,spell from damage_taken where run_id=? and guid in ({q}) and spell in {SP} and kind='spell' and t between ? and ? order by t", (R, b, end)).fetchall()
            for d, g, p in dead:
                h = c.execute('select t,spell,kind,original from damage_taken where run_id=? and guid=? and t<=? and damage>0 order by t desc limit 1', (R, g, d + 50)).fetchone()
                ago = min(((d - x[0]) / 1000 for x in hits if x[0] <= d + 50), default=None)
                t['deaths'].append(f"{name} {route} {M[g][0]} ({M[g][1]}) at {(d - b) / 1000:.1f} s by {h and h[1]} {h and h[2]}, {ago and round(ago, 1)} s after a bellow, killer {json.loads(p).get('killer_name')}")
                if h and h[1] in SP: t['bellowdeath'].append(1)
            strikes = []
            for x in hits:
                if not strikes or x[0] - strikes[-1][0] > 700: strikes.append(x)
            for x, _, spell in strikes:
                who = {h[1] for h in hits if 0 <= h[0] - x <= 700}
                ser = [(y - x) / 1000 for y, in c.execute('select t from heal_done where run_id=? and guid=? and spell=? and t between ? and ?', (R, H, SER, x - 6000, x + 8000))]
                t['heal8'].append(sum(a or 0 for a, in c.execute(f'select effective from heal_done where run_id=? and target in ({uq}) and t between ? and ?', (R, x, x + 8000))) / 1e6)
                need = False
                for g in who:
                    lo = [100 * h / m for h, m in c.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?', (R, g, x, x + 9000)) if m]
                    if lo: t['low'].append(min(lo)); t['lowhealer' if g == H else 'lowother'].append(min(lo))
                    two = [100 * h / m for h, m in c.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?', (R, g, x, x + 1200)) if m]
                    need |= bool(two) and min(two) < 50
                t['strikes'].append(spell)
                t['before'].append(any(y < 0 for y in ser)); after = min((y for y in ser if y >= 0), default=99); t['after'].append(after)
                r = c.execute("select payload from event_row where run_id=? and guid=? and feature='rotation' and type='blow_heal' and t between ? and ? and payload like '%\"struck\"%' order by abs(t-?) limit 1", (R, H, x - 300, x + 1500, x)).fetchone()
                ready = None
                if r: ready = next((int(p.split(':')[1]) for p in json.loads(r[0])['heals_ready'].split() if p.startswith(f'{SER}:')), None)
                healer_dead = any(d[1] == H and d[0] <= x + 100 for d in dead)
                t['ready'].append(None if healer_dead else ready); t['need2'].append(None if not need or healer_dead else after <= 2)
                if verbose: print(name, route, M[H][0], f'{(x - b) / 1000:.1f}', spell, 'ready', ready, 'below50', need, 'serenity', ser, f"heal8 {t['heal8'][-1]:.2f}")
    for route, t in sorted(T.items()):
        k = [f for f in t['fights'] if f]
        print(f"{name} {route}: {len(t['fights'])} fights, {len(k)} kills, median {med(k):.0f} s, max {max(k, default=0):.0f} s; deaths {sum(t['dead'])}, fights with one {sum(d > 0 for d in t['dead'])}, wipes {sum(t['wipe'])}, bellow's {len(t['bellowdeath'])}")
        low = sorted(t['low'])
        print(f"   {len(t['strikes'])} strikes; healing in 8 s median {med(t['heal8']):.2f} M; lowest health median {med(low):.0f} p10 {low[len(low) // 10] if low else 0:.0f}, healer {med(t['lowhealer']):.0f}, others {med(t['lowother']):.0f}")
        if 'Serenity' and '23320902' in route:
            rd = [x for x in t['ready'] if x is not None]; nd = [x for x in t['need2'] if x is not None]
            print(f"   Serenity: in the 6 s before {sum(t['before'])}, within 2 s after {sum(a <= 2 for a in t['after'])} of {len(t['after'])}; ready at the strike {sum(x > 0 for x in rd)} of {len(rd)} read; a member below 50 percent: within 2 s in {sum(nd)} of {len(nd)}")
        for d in t['deaths']: print('     ', d)
