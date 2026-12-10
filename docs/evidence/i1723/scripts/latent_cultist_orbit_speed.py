"""Fit the Latent Cultist spirits' angular speed round the well from retail tick positions.
Spawns: 1292899 burst hit positions (the spirit's spawn spot and time). Ticks: 1288554 damage target positions.
For a candidate angular speed w (deg/s) and centre, each spawn predicts a spirit path; a tick is explained when it lies
within 6 yd of some spirit predicted at its time. Scores the fraction of ticks explained, Stage One only (before Invoke)."""
import json, sys, glob, os, math, collections
root = sys.argv[1]
USE_REND = int(os.environ.get('USE_REND','1')); REND_DELAY = int(os.environ.get('REND_DELAY','6000'))
fights = collections.defaultdict(lambda: {'b': [], 't': [], 'inv': None, 'rit': None})
for f in glob.glob(os.path.join(root, '*.json')):
    try: d = json.load(open(f))
    except Exception: continue
    ev = []
    def walk(x):
        if isinstance(x, dict):
            for k, v in x.items():
                if k == 'data' and isinstance(v, list) and v and isinstance(v[0], dict) and 'timestamp' in v[0]:
                    ev.extend(v); return
                walk(v)
    walk(d)
    for e in ev:
        k = (os.path.basename(f)[:8], e.get('fight'))
        a = e.get('abilityGameID')
        if 'x' not in e: continue
        if a == 1292899 and e['type'] == 'damage': fights[k]['b'].append((e['timestamp'], e['x']/100, e['y']/100))
        if a == 1288554 and e['type'] == 'damage': fights[k]['t'].append((e['timestamp'], e['x']/100, e['y']/100))
        if a == 1287434 and e['type'] == 'damage': fights[k].setdefault('r', collections.defaultdict(list))[e.get('targetID')].append((e['timestamp'], e['x']/100, e['y']/100))
# a burst hits several players at one moment: one spawn per (time, cluster)
def spawns(b):
    out = []
    for ts, x, y in sorted(b):
        if out and abs(out[-1][0]-ts) < 300 and math.hypot(out[-1][1]-x, out[-1][2]-y) < 12: continue
        out.append((ts, x, y))
    return out
data = []
seen = set()
for k, v in fights.items():
    if not v['b'] or not v['t']: continue
    sig = (len(v['b']), len(v['t']), v['t'][0][0])
    if sig in seen: continue
    seen.add(sig)
    sp = spawns(v['b'])
    if USE_REND:
        for tgt, rows in v.get('r', {}).items():
            rows.sort(); run = [rows[0]]
            for r in rows[1:] + [None]:
                if r is None or r[0] - run[-1][0] > 3000:
                    ts, x, y = run[-1]; sp.append((ts + REND_DELAY, x, y)); run = [r] if r else []
                else: run.append(r)
    data.append((k, sp, sorted(v['t'])))
print('fights', [(k, len(s), len(t)) for k, s, t in data])
def score(w, cx, cy, window):
    hit = tot = 0
    for k, sp, ticks in data:
        for ts, x, y in ticks:
            cands = [s for s in sp if 0 <= ts - s[0] <= window*1000]
            if not cands: continue
            tot += 1
            for s0, sx, sy in cands:
                r = math.hypot(sx-cx, sy-cy); th = math.atan2(sy-cy, sx-cx) + math.radians(w)*(ts-s0)/1000
                if math.hypot(cx + r*math.cos(th) - x, cy + r*math.sin(th) - y) <= 7: hit += 1; break
    return hit, tot


import math
def score_v(v, cx, cy, window):
    hit = tot = 0
    for k, sp, ticks in data:
        for ts, x, y in ticks:
            cands = [s for s in sp if 0 <= ts - s[0] <= window*1000]
            if not cands: continue
            tot += 1
            for s0, sx, sy in cands:
                r = max(math.hypot(sx-cx, sy-cy), 1.0); th = math.atan2(sy-cy, sx-cx) - (v/r)*(ts-s0)/1000
                if math.hypot(cx + r*math.cos(th) - x, cy + r*math.sin(th) - y) <= 7: hit += 1; break
    return hit, tot
for cx, cy in [(-1.0, 208.8), (0.18, 205.8)]:
    print('centre', cx, cy)
    for v in [1.5,2.0,2.25,2.5,2.75,3.0,3.5,4.0]:
        h,t=score_v(v,cx,cy,40); print('  v %.2f yd/s frac %.3f' % (v, h/t))
    for w in [-8.0,-8.5,-9.0]:
        h,t=score(w,cx,cy,40); print('  w %+.1f frac %.3f' % (w, h/t))
# radii of spawns
import statistics
rs=[math.hypot(sx+1.0, sy-208.8) for k,sp,t in data for s0,sx,sy in sp]
print('spawn radius median %.1f q %s' % (statistics.median(rs), sorted(round(r) for r in rs)))
