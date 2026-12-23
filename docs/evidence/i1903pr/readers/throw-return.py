"""Each Overwhelming Onslaught throw of three Nalorakk pulls: where the charge would land against the Forceful Slam circle, the old and
the new answer of `BotHazard::ChargeMeetsStrike`, and how long the member was out of melee reach.  usage: throw-return.py EVENTS.sqlite"""
import sqlite3, json, math, sys, statistics as st
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
W = {'aa': (1797992527196, 1797992702261, 95), 'ab': (1797992498649, 1797992689316, 100), 'ad': (1797992668104, 1797992842974, 110)}
BODY, OWN, REACH, SLAM = 8.07, 1.5, 10.9, 6.0
out = {'Arms': [], 'Subtlety': []}; saved = {}
def leaves(b, s, f, left):
    away = math.dist(b, f); land = [b[i] + (f[i] - b[i]) * BODY / away for i in (0, 1)]
    charge = math.dist(land, f) / 25; best = None
    for r in (BODY, REACH - .5):
        for i in range(48):
            a = i * 2 * math.pi / 48; p = (b[0] + r * math.cos(a), b[1] + r * math.sin(a))
            if math.dist(p, s) > SLAM + OWN + 2: 
                t = charge + (math.dist(p, land) + OWN) / 7 + .8; best = t if best is None else min(best, t)
    return math.dist(land, s), best, charge
for k, (t0, t1, g0) in W.items():
    for role, g in (('Arms', g0 + 2), ('Subtlety', g0 + 4)):
        for t, p in db.execute("select t,payload from event where run_id=3 and guid=? and t between ? and ? and subsystem='Combat' and feature='knockback' and type='started' and payload like '%1297794%' order by t", (g, t0, t1)).fetchall():
            d = json.loads(p); b = (d['origin_x'], d['origin_y']); f = (d['to_x'], d['to_y'])
            h = db.execute("select payload from event where run_id=3 and guid between ? and ? and t between ? and ? and feature='avoid' and type='hazard' and payload like '%1297797%' order by t limit 1", (g0, g0 + 4, t - 500, t + 3000)).fetchone()
            if not h: continue
            h = json.loads(h[0]); s = (h['hazard_x'], h['hazard_y'])
            pos = [(tt, math.dist((x, y), b)) for tt, x, y in db.execute("select t,x,y from event where run_id=3 and guid=? and t between ? and ? and x is not null order by t", (g, t + 300, t + 9000))]
            # The flight ends 1.1 s after the throw; the first samples of it are still in reach. Back: in reach for good, or for 1 s.
            back = next(((tt - t) / 1000 for i, (tt, r) in enumerate(pos) if tt > t + 1050 and all(q <= REACH for u, q in pos[i:] if u < tt + 1000)), None)
            yd, need, charge = leaves(b, s, f, 3.9)
            used = db.execute("select payload from event where run_id=3 and guid=? and t between ? and ? and type='move_ability' and payload like '%\"result\":\"ok\"%' order by t", (g, t, t + 5000)).fetchone()
            gap = json.loads(used[0])['name'] + ' ' + json.loads(used[0])['result'] if used else 'no gap closer'
            # Heroic Leap in the flight ends the throw: the member never lands where the throw aims, and no charge is needed.
            leapt = used is not None and json.loads(used[0])['name'] == 'Heroic Leap'
            if leapt:
                print(f"{k} {role:8} throw {(t-t0)/1000:6.1f} s | in the pull: {gap} in the flight, lands beside the boss: left out")
                continue
            out[role].append(back if back is not None else 9)
            line = f"{k} {role:8} throw {(t-t0)/1000:6.1f} s | in the pull: {gap}, back in reach after {back} s"
            if role == 'Arms':
                line += (f" | charge lands {yd:.1f} yd from the slam's centre (circle with the margin 8.5): old rule {'refused' if yd < 8.5 else 'allowed'}, "
                         f"new rule needs {need:.1f} s of 3.9 s: {'allowed' if need <= 3.9 else 'refused'}, computed return {1.1 + charge:.1f} s")
            print(line)
            if role == 'Arms' and back:
                saved[k] = saved.get(k, 0) + back - 1.1 - charge
for role, v in out.items(): print(role, 'out of reach after a throw: median %.1f s, worst %.1f s, %d throws' % (st.median(v), max(v), len(v)))
for k, v in saved.items(): print(f'{k}: Arms back {v:.1f} s earlier over the pull, computed')
