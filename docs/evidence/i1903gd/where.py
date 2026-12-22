"""where.py: the healer's damage by place (trash by creatures alive, each boss) and spell. k/s, damaging casts a minute, hits, damage a hit. Reads /tmp/gd/sides.pkl"""
import os, pickle, collections, bisect, sys
R = pickle.load(open(os.environ.get('GD_TMP', '/tmp/gd') + '/sides.pkl', 'rb'))
N = {285452: 'Lava Burst', 285466: 'Lava Burst overload', 188389: 'Flame Shock', 188443: 'Chain Lightning', 188196: 'Lightning Bolt', 378597: 'Acid Rain', 45284: 'Lightning Bolt overload', 45297: 'Chain Lightning overload', 0: 'Melee', 51505:'Lava Burst cast', 470411:'Flame Shock cast'}
BINS = ((1, 1), (2, 4), (5, 9), (10, 99))
def alive(r):
    life = {}
    for v in r['pdmg'].values():
        for t, a, g, e in v:
            x = life.get(g); life[g] = (min(x[0], t), max(x[1], t)) if x else (t, t)
    n = collections.Counter()
    for a, b in life.values():
        if b - a < 1: continue
        for s in range(int(a), int(b) + 1): n[s] += 1
    return n
def place(r, al, s):
    for n, lo, hi in r['boss']:
        if lo <= s <= hi: return n
    k = al.get(int(s), 0)
    return next((f'trash {a}-{b}' for a, b in BINS if a <= k <= b), None)
def hdead(r): return min([t for t, m in r['dead'] if m == r['h']] or [1e9])
if __name__ == '__main__':
    G = collections.defaultdict(lambda: dict(sec=0, amt=collections.Counter(), hit=collections.Counter(), cast=collections.Counter(), party=0))
    for r in R:
        al = alive(r); hd = hdead(r) if r['side'] == 'ours' else 1e9; keys = [r['label']] if r['side'] == 'ref' else ['ours', 'ours ' + r['label'][:2]]
        for k in keys:
            for s in range(int(r['end'])):
                p = place(r, al, s)
                if p and s < hd: G[k, p]['sec'] += 1
            for t, sp, a, g, e, pet, c in r['dmg']:
                p = place(r, al, t)
                if p and t < hd: x = G[k, p]; x['amt'][sp] += a; x['hit'][sp] += 1
            for t, sp in r['casts']:
                p = place(r, al, t)
                if p and t < hd: G[k, p]['cast'][sp] += 1
            for v in r['pdmg'].values():
                for t, a, g, e in v:
                    p = place(r, al, t)
                    if p and t < hd: G[k, p]['party'] += a
    K = ['+24', '+25', '+25b', '+25c', '+22', '+19', '+18', '+17', 'ours', 'ours dj', 'ours dn', 'ours dm', 'ours nw']; P = [f'trash {a}-{b}' for a, b in BINS] + ['The Hoardmonger', 'Sentinel of Winter', 'Nalorakk']
    names = sorted({p for _, p in G})
    print(names)
    for p in P:
        print(f'\n## {p}\n' + 'k/s'.ljust(26) + ' '.join(k.rjust(8) for k in K)); f = lambda k: G[k, p] if (k, p) in G else None
        print('seconds'.ljust(26) + ' '.join((str(f(k)['sec']) if f(k) else '-').rjust(8) for k in K)); T = {k: sum(f(k)['amt'].values()) for k in K if f(k)}
        print('healer k/s'.ljust(26) + ' '.join((f"{T[k] / f(k)['sec'] / 1e3:.1f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
        print('party k/s'.ljust(26) + ' '.join((f"{f(k)['party'] / f(k)['sec'] / 1e3:.0f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
        S = collections.Counter()
        for k in K[:9]:
            if f(k) and f(k)['sec']:
                for sp, a in f(k)['amt'].items(): S[sp] = max(S[sp], a / f(k)['sec'])
        for sp, _ in S.most_common(9):
            print((f'{sp} ' + N.get(sp, '?')).ljust(26) + ' '.join((f"{f(k)['amt'][sp] / f(k)['sec'] / 1e3:.1f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
            print('   hits/min, k a hit'.ljust(26) + ' '.join((f"{60 * f(k)['hit'][sp] / f(k)['sec']:.0f},{f(k)['amt'][sp] / max(1, f(k)['hit'][sp]) / 1e3:.0f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
        for sp, n in ((470411, 'Flame Shock'), (51505, 'Lava Burst'), (188443, 'Chain Lightning'), (188196, 'Lightning Bolt'), (444995, 'Surging Totem'), (108287, 'Totemic Projection'), (5394, 'Healing Stream'), (61295,'Riptide'), (1064,'Chain Heal'), (77472,'Healing Wave'), (8004,'HW button')):
            print(('casts/min ' + n).ljust(26) + ' '.join((f"{60 * f(k)['cast'][sp] / f(k)['sec']:.2f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
        print('casts/min all'.ljust(26) + ' '.join((f"{60 * sum(f(k)['cast'].values()) / f(k)['sec']:.1f}" if f(k) and f(k)['sec'] else '-').rjust(8) for k in K))
