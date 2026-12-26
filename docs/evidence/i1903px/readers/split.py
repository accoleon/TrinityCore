"""Every second of a key by section: fight with its damage a second and creatures, dead members, waiting, walking. One rule for logs and keys.
split.py ARCHIVE:RUN PARTY[,PARTY]   (the logs are those of the keys' routes)"""
import sys, importlib.machinery, importlib.util
from collections import defaultdict
from pathlib import Path
T = Path('/home/accoleon/wowmidnight/tools')
sys.path[:0] = [str(T/'mplus-compare'), str(T/'mplus-run'), str(T/'lib')]
def load(name, path):
    l = importlib.machinery.SourceFileLoader(name, str(path)); m = importlib.util.module_from_spec(importlib.util.spec_from_loader(name, l)); sys.modules[name] = m; l.exec_module(m); return m
MC = load('mplus_compare', T/'mplus-compare/mplus-compare')
import timeline, byplace, places, archive as arc
timeline.MC = MC; byplace.MC = MC
LAY = T/'mplus-run/dungeons/den-of-nalorakk.toml'
SECT = [('to The Hoardmonger', 0, 3207), ('The Hoardmonger', 3207, None), ('to the Sentinel', 3207, 3208), ('Sentinel', 3208, None), ('to Nalorakk', 3208, 3209), ('Nalorakk', 3209, None)]

def cut(side, end):
    b, out = side.boss, []
    for name, a, z in SECT:
        if z is None:
            if a in b: out.append((name, b[a][0], b[a][1]))
        else:
            lo = 0 if a == 0 else b[a][1] if a in b else None
            if lo is not None: out.append((name, lo, b[z][0] if z in b else end))
    return out

def moved(track, t):   # yards a second of the tank over the 4 s round t
    p = [q for q in track if t-3 <= q[0] <= t+4]
    return None if len(p) < 2 or p[-1][0]-p[0][0] < 1 else (((p[-1][1]-p[0][1])**2+(p[-1][2]-p[0][2])**2)**.5)/(p[-1][0]-p[0][0])

def table(label, side, damage, track, dead, rest):
    dmg = defaultdict(float)
    for x in damage: dmg[int(x.t)] += x.amount
    print(label)
    for name, a, z in cut(side, side.n):
        c, d, n, tot = defaultdict(int), 0, 0, 0
        for s in range(int(a), min(int(z), side.n)):
            if side.fight[s]:
                k = 'fight'; n += len(side.alive[s]); tot += dmg[s]
                if any(u <= s < v for u, v in dead): c['(dead in fight)'] += 1
            elif any(u <= s < v for u, v in dead): k = 'dead'
            elif any(u <= s < v for u, v in rest): k = 'drink'
            else:
                v = moved(track, s); k = 'walk' if v is None or v > 2.5 else 'stand'
            c[k] += 1
        f = c['fight'] or 1
        print(f"  {name:20s} {a:6.0f}-{z:6.0f} {z-a:5.0f} s: fight {c['fight']:4d} at {tot/f/1e6:5.2f}M/s, {n/f:4.1f} creatures, {tot/1e6:6.0f}M | walk {c['walk']:3d} stand {c['stand']:3d} drink {c['drink']:3d} dead {c['dead']:3d} (dead in fight {c['(dead in fight)']})")

def log(run):
    lay = places.Layout(LAY); r = MC.resolve_ref(run, MC.WclCache(str(MC.runtime_root()/'cache/warcraftlogs')))
    damage, taken, side = places.log_side(MC, lay, r); L = timeline.read_log(run, str(LAY), str(MC.runtime_root()/'cache/warcraftlogs'))
    return lay, r, damage, side, L

def key(path, party):
    db = arc.Archive(path); lay = places.Layout(LAY)
    k = next(x for x in db.keys(MC.SPEC_NAMES, lay.mode) if x.label == party); rows = db.read(k)
    side = places.Side(lay, rows.damage, [x for x in rows.taken if x.entry], rows.end)
    track = [((t-k.start_ms)/1000, x, y) for t, x, y in db.con.execute('select t,x/100.0,y/100.0 from member_sample where guid=? and run_id=? order by t', (k.role('tank'), k.run))]
    dead = [(t, next((x for x, w in sorted(rows.revived) if w == g and x >= t), rows.end)) for t, g in rows.died]
    rest, since = [], None
    for t, p in db.con.execute("select t, json_extract(payload,'$.result') from event_row where instance_id=? and run_id=? and feature='pull' and type='healer_hold' order by t", (k.instance, k.run)):
        if p == 'held': since = since or (t-k.start_ms)/1000
        elif since: rest.append((since, (t-k.start_ms)/1000)); since = None
    return db, k, rows, side, track, dead, rest

if __name__ == '__main__':
    done = set()
    for a in sys.argv[1:]:
        path, ps = a.split('@')
        for p in ps.split(','):
            db, k, rows, side, track, dead, rest = key(path, p); run = (k.route or '').replace('log-', '')
            if run.isdigit() and run not in done:
                done.add(run); lay, r, d, s, L = log(run)
                table(f'LOG {run}', s, d, L['track'][L['tank']], [x for v in L['dead'].values() for x in v], [])
            table(f'{path.split("/")[-2]} {p} {k.route}', side, rows.damage, track, dead, rest)
