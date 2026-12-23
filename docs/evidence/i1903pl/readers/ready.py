"""ready.py: whether the cooldowns ready at a gather's stand change what its members lose over what the projection expects: the tank's own defensives (Dancing Rune Weapon, Icebound Fortitude, Vampiric Blood), the healer's
externals and group cooldowns, the dealers' majors. A spell is ready when its last cast lies further back than its shortest recorded gap. Loss = the sum the chance is made of (replay.measured), over the projection's."""
import base as B, sqlite3, json, collections as C, statistics as S
R = B.R
SP = dict(tank={49028: 'Dancing Rune Weapon', 48792: 'Icebound Fortitude', 55233: 'Vampiric Blood', 48707: 'Anti-Magic Shell'}, ext={6940: 'Blessing of Sacrifice', 633: 'Lay on Hands', 1022: 'Blessing of Protection', 31821: 'Aura Mastery', 31884: 'Avenging Wrath', 642: 'Divine Shield', 498: 'Divine Protection'})
ALL = {**SP['tank'], **SP['ext']}
def casts(s):
    c = sqlite3.connect(f'file:{B.W}/raw/{s}.sqlite?mode=ro', uri=True); nm = dict(c.execute('select guid,name from bot')); out = C.defaultdict(list)
    for t, g, p in c.execute("select t,guid,payload from event where run_id=3 and subsystem='Combat' and type='cast' order by t"):
        sp = json.loads(p).get('spell')
        if sp in ALL: 
            v = out[nm.get(g), sp]
            if not v or t - v[-1] > 1500: v.append(t)
    return out
if __name__ == '__main__':
    L = R.lib('tree'); R.health(R.load('no', 'nb', 'mj')); K = {s: casts(s) for s in ('no', 'nb', 'mj')}
    gap = {}
    for sp in ALL:
        v = sorted((b - a) / 1000 for k in K.values() for (n, q), t in k.items() if q == sp for a, b in zip(t, t[1:]))
        if v: gap[sp] = v[len(v) // 50]; print(ALL[sp], 'casts', len(v), 'shortest gap', round(v[0]), '2 %', round(gap[sp]), 'median', round(v[len(v) // 2]))
    F = [f for f in R.load('no', 'nb', 'mj') if R.judged(f) and f['spec'] == 'Blood']; X = []
    for f in F:
        x, o = R.project(L, f); m = R.measured(f); t0 = f['t1'] - int(f['o']['fight_s'] * 1000); d = f['d']; mem = [a.split(':') for a in d['members'].split()]; r = {}
        for ro, S_ in (('t', SP['tank']), ('h', SP['ext'])):
            who = next((a[0] for a in mem if a[1] == ro), None)
            for sp in S_:
                if sp in gap: r[sp] = not any(t0 + d['proj_draw_s'] * 1000 - gap[sp] * 1000 < t < t0 for t in K[f['src']].get((who, sp), []))
        X.append((f, o[0] / 1.1, o[1] / 7.75, m[0], m[1], r, R.event(f)))
    def line(n, v): 
        if len(v) > 5: print(f"{n:44} {len(v):3} | tank: seen over projected {sum(x[3] for x in v) / max(1e-9, sum(x[1] for x in v)):.2f}, reached nothing {sum(bool(x[6]) and x[6][1] == 't' for x in v)} of {sum(x[1] * 1.1 for x in v):.1f} | others {sum(x[4] for x in v) / max(1e-9, sum(x[2] for x in v)):.2f}, {sum(bool(x[6]) and x[6][1] == 'o' and x[6][2] for x in v)} of {sum(x[2] * 7.75 for x in v):.1f}")
    line('all', X)
    for sp in gap: line(ALL[sp] + ' ready', [x for x in X if x[5].get(sp)]); line(ALL[sp] + ' on cooldown', [x for x in X if sp in x[5] and not x[5][sp]])
    two = lambda x: x[5].get(49028, 0) + x[5].get(48792, 0)
    for n in (0, 1, 2): line(f'of the weapon and the fortitude ready: {n}', [x for x in X if two(x) == n])
    big = [x for x in X if R.size(x[0]) >= 8]
    for n in (0, 1, 2): line(f'8 and more creatures, ready: {n}', [x for x in big if two(x) == n])
