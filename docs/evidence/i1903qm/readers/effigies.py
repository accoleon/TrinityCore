"""effigies.py WORK SET...: one line for every Starvation Effigy of a set's keys (pickles of i1903qf/readers/mj.py under WORK/SET), its orders below it.
Seconds from the key's start. tank/spirit: yards from the Effigy to them as it came; mem: yards of every member then; hit: seconds until the first damage of a member; life; casts it finished
while the party fought it. phase: draw, stand (the gather holds the members at the wait point) or fight."""
import sys, math, collections as C
sys.dont_write_bytecode = True
import os; sys.path.insert(0, os.environ.get('MJ', '/tmp/i1903qm/r/docs/evidence/i1903qf/readers'))
import mj
EF, SP, HU = 245567, 245855, 1238801
low = lambda u: int(str(u).split('-')[-1], 16) if '-' in str(u) else int(u)
def read(P, until=1e9):
    mem = P['mem']; tk = next(g for g in mem if mj.role(mem[g]) == 'tank'); E = {}; pos = {}; sp = {}; orders = C.defaultdict(list); byid = {}; phases = []
    def e(u): return E.setdefault(u, dict(t=None, xy=None, hit=None, dead=None, casts=[], dmg=C.Counter(), by=None, victim=None, whit={}))
    for t, g, f, y, d, x, z in P['ev']:
        if t > until: break
        if g in mem and x is not None:
            pos[g] = (x, z)
            for q in E.values():
                q.setdefault('tr', []).append((t, g, x, z)) if not q['dead'] and q['t'] is not None else None
        if f == 'pull' and y == 'stand_pack':
            for u in (d.get('units') or '').split(';'):
                a = u.split(':')
                if a[0] == str(SP) and len(a) > 2: sp['stand'] = (float(a[1]), float(a[2]), t)
        if y == 'enemy_cast_begin' and d.get('caster_entry') == SP: sp[d['caster_guid']] = (d['caster_x'], d['caster_y'], t)
        if f == 'pull' and y == 'chain':
            r = d.get('result')
            if r == 'begin': phases.append([t, None, None, d])
            elif r == 'stand' and phases and not phases[-1][1]: phases[-1][1] = t
            elif phases and not phases[-1][2] and 'stop_yd' in d and 'wait_idx' in d: phases[-1][2] = t; phases[-1].append(r)
        u = None
        if y == 'enemy_cast_begin' and d.get('caster_entry') == EF: u, xy = d['caster_guid'], (d['caster_x'], d['caster_y'])
        elif f == 'pull' and y in ('engaged', 'add') and d.get('entry') == EF: u, xy = low(d['guid']) if 'guid' in d else None, (d['x'], d['y'])
        if u:
            q = e(u)
            if q['t'] is None:
                q['t'] = t; q['xy'] = xy; q['pos'] = dict(pos); q['spirit'] = min((math.dist(s[:2], xy) for s in sp.values() if t - s[2] < 20), default=None); q['victim'] = d.get('victim')
        if y == 'enemy_cast' and d.get('spell') == HU: e(d['caster_guid'])['casts'].append(t)
        if f == 'damage' and y == 'done' and d.get('target_entry') == EF:
            q = e(low(d['target_guid'])); q['dmg'][mem.get(g, '?')] += d['amount']
            if q['hit'] is None: q['hit'] = t; q['by'] = mem.get(g)
            q['whit'].setdefault(g, t)
            if d.get('killed'): q['dead'] = t
        if f == 'pull' and y == 'kill' and d.get('entry') == EF: e(low(d['guid']))['dead'] = e(low(d['guid']))['dead'] or t
        if f == 'controller' and y == 'order' and d.get('kind') == 'target' and d.get('target_entry') == EF:
            o = byid.setdefault(d['order_id'], dict(u=d['target_guid'], who=mem.get(g) or d.get('bot'), g=g, st=[]))
            if len(o['st']) == 0: orders[o['u']].append(o)
            o['st'].append((t, d['state'], d.get('reason'), pos.get(g)))
    return E, orders, phases, tk
def phase(ph, t):
    for p in reversed(ph):
        if p[0] <= t: return 'draw' if not p[1] or t < p[1] else 'stand' if not p[2] or t < p[2] else 'fight'
    return 'fight'
if __name__ == '__main__':
    W = sys.argv[1]
    for s in sys.argv[2:]:
        for P in mj.load(f'{W}/{s}'):
            E, O, ph, tk = read(P); m = P['mem']
            for u, q in sorted(E.items(), key=lambda a: a[1]['t'] or 1e9):
                if q['t'] is None: print(s, P['s'], u, 'no position', q['casts'][:3]); continue
                d = {m[g]: round(math.dist(p, q['xy'])) for g, p in q['pos'].items() if g in m}
                r = lambda v: '-' if v is None else round(v - q['t'], 1)
                print(f"{s} {P['s']} +{P['lv']} {u} t={q['t']:.0f} {phase(ph, q['t'])} at={q['xy'][0]:.0f},{q['xy'][1]:.0f} tank={d.get(m[tk])} spirit={'-' if q['spirit'] is None else round(q['spirit'])} mem={ {a[:3]: b for a, b in d.items()} } hit={r(q['hit'])} by={q['by']} life={r(q['dead'])} casts={len(q['casts'])}")
                for o in O.get(u, []):
                    f0 = lambda a: '-' if a is None else round(math.dist(a, q['xy']))
                    print('      ', o['who'], ' '.join(f"{b}{'{'+c+'}' if c else ''}@{a - q['t']:.1f}/{f0(p)}yd" for a, b, c, p in o['st']))
