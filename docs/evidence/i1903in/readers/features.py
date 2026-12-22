"""features.py: one row a recorded gather for the fit of the chance: the sums over the projected seconds of the squared loss shares (tank, others; with and without the party's haste), what is ready at the first contact, what is met and what happened -> proj/features.pkl."""
import pickle
import lib, projlib as P
from projlib import D, mult, met, died, F, case, setup, arr, trace, NOW
KEY = {('r5',2):'p5',('r6',5):'p6',('ie',3):'ie',('ii',5):'ii',('im',2):'im',('hx',6):'hx6',('hx',8):'hx8',('ib',3):'ib3',('ib',4):'ib4',('hu',4):'hu4',('hu',5):'hu5',('w1',5):'w1',('w2',7):'w2'}
if __name__ == '__main__':
    fl = {k: [lib.index(f) for f in lib.load(k)] for k in KEY.values()}; lib.cooldowns([f for v in fl.values() for f in v]); g = {(k, x['d']['group'], x['d']['seq']): x for k, v in fl.items() for f in v for x in lib.gathers(f)}; out = []
    hist, held = NOW('old', ('-DAT_FIRST',)), NOW('now')
    for f in F:
        if not met(f): continue
        L = held if f['set'][0] == 'w' else hist
        x = g.get((KEY[f['set'], f['key'][1]], f['key'][2], f['d']['seq']))
        r = dict(set=f['set'], run=f['key'][1], group=f['key'][2], seq=f['d']['seq'], level=f['level'], n=len(met(f)), died=died(f), wipe=bool(x and x['wipe']), boss=bool(x and x['boss']), lust=bool(f['d']['lust']), burst=f['d']['burst_ready'], spirits=sum(e == P.SPIRIT for h, e, a in met(f)), givers=sum(e == P.YEARLING for h, e, a in met(f)), bearers=sum(e == P.MATRIARCH for h, e, a in met(f)), beside=f['d'].get('beside') or 0, pulls=f['d']['route_pulls'], chain=f['d']['chain'], fight=f['o']['fight_s'], joined=bool(x))
        if x: r['ready'] = {lib.CD[s][1]: lib.left(x['f'], s, x['stand']) <= 0 for s in lib.CD}; r['mana'] = x['d'].get('mana')
        for on in (0, 1):
            P.ENRAGE['on'] = bool(on); tr, names, mx = trace(L, f); role = [f['role'][m] for m in names]; T = O = 0.0; Th = Oh = 0.0; dr = f['d']['proj_draw_s']
            for s, row in enumerate(tr):
                h = r['lust'] and dr <= s < dr + 40
                for i, (pool, loss) in enumerate(row):
                    v = (loss / max(pool, .5 * mx[i], 1)) ** 2
                    if role[i] == 't':
                        if h: Th += v
                        else: T += v
                    elif h: Oh += v / (len(names) - 1)
                    else: O += v / (len(names) - 1)
            r['x', on] = (T, Th, O, Oh, len(tr)); r['v', on] = [(r['lust'] and dr <= s < dr + 40, s - dr, next((l / max(p, .5 * m, 1) for (p, l), m, q in zip(row, mx, role) if q == 't'), 0.0), [l / max(p, .5 * m, 1) for (p, l), m, q in zip(row, mx, role) if q != 't']) for s, row in enumerate(tr)]
        rw = P.rows(f); pl = P.pools(f); mean = sum(v for n, v in pl.items() if f['role'][n] != 't') / 4; r['bursts'] = sum(rw[e][1] * rw[e][2] for h, e, a in met(f)) / mean ** 2 * r['x', 1][4]
        out.append(r)
    pickle.dump(out, open(P.TMP / 'features.pkl', 'wb')); print(len(out), sum(r['joined'] for r in out))
