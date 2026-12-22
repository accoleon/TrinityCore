"""The recorded stands again with another target rule: each dealer's single-target damage of a second goes where the rule sends it, the area damage
falls as recorded (a creature that outlives its record takes the median of the others). replay.py stands.pkl incoming-seeds.txt"""
import pickle, sys, itertools, statistics as st, collections as C
import numpy as np
S = pickle.load(open(sys.argv[1], 'rb'))
IN = {}
for l in open(sys.argv[2]).read().split('\n')[1:]:
    f = l.split('\t')
    if len(f) > 4: IN[int(f[0])] = (float(f[3]), float(f[4]))
MEMBER = 1.2e6; CASTERS = {241814, 241872, 245139}
FIRST, PERIOD = 8.0, 6.0          # Insatiable Hunger 1238801: from the Effigy's summon to the first finished cast, and to the next
def rate(e, lv): t, o = IN.get(e, (80000, 5000)); s = 1.1 ** (lv - 24); return (o + .3 * t) * s / MEMBER
def run(stand, rule, W=.08, p=2, caster=.08, hold=1.5, margin=1.0, react=1.0):
    cr = stand['creatures']; lv = stand['level']; n = stand['n']; hp = {}; died = {}; cur = {}; onE = {}
    maxT = 260; arr = {z: c['a'] for z, c in cr.items()}
    for z, c in cr.items(): hp[z] = c['hp'] - c['before']
    sp = stand['spirit']; total = 0.; dealers = ('Arms', 'Feral', 'Outlaw'); pool = {d: [sum(c['by'].get(d, [0] * n)[s] for c in cr.values()) for s in range(n)] for d in dealers}
    mean = {d: sum(pool[d]) / max(1, sum(1 for v in pool[d] if v)) for d in dealers}
    first34 = 0; onsp34 = 0; onsp = 0; spDead = None
    eff = sorted(z for z, c in cr.items() if c['e'] == 245567); prio = None; areaLast = []; asked = set()
    for s in range(maxT):
        live = [z for z in cr if z not in died and arr[z] <= s and hp[z] > 0]
        if spDead is not None:
            for z in eff:
                if arr[z] > spDead and z not in died: died[z] = None          # a dead Spirit of Hunger summons none
            live = [z for z in live if z not in died]
        if not live and s >= n: break
        ar = {z: (cr[z]['area'][s] if s < n else 0) for z in live}
        ms = [cr[z]['area'][s] for z in cr if s < n and cr[z]['area'][s] > 0]; m = st.median(ms) if ms else (st.mean(areaLast[-5:]) if areaLast else 0)
        areaLast.append(m)
        for z in live:
            d = cr[z]['dead']
            if d is not None and s > d: ar[z] = m                          # it outlives its record
        give = C.Counter(); a5 = st.mean(areaLast[-5:])
        if live:
            hmax = max(hp[z] for z in live)
            score = {z: rate(cr[z]['e'], lv) + W * (hp[z] / hmax) ** p + (caster if cr[z]['e'] in CASTERS else 0) for z in live if cr[z]['e'] != 245567}
            if rule == 'health': score = {z: hp[z] for z in score}
            if score:
                best = max(score, key=score.get)
                if prio not in score or score[best] > hold * score[prio]: prio = best
            for d in dealers:
                v = pool[d][s] if s < n else mean[d]
                if rule == 'recorded' and s < n:
                    for z in cr:
                        q = cr[z]['by'].get(d, [0] * n)[s]
                        if q: give[z if z in live else (prio if prio in live else live[0])] += q
                    continue
                tgt = prio if prio in live else live[0]
                e = [z for z in live if cr[z]['e'] == 245567 and s - arr[z] >= react]
                if e and rule == 'all to the Effigy': tgt = e[0]
                if e and rule == 'shared':
                    if onE.get(d) in e: tgt = onE[d]
                    else:
                        for z in e:
                            due = FIRST; age = s - arr[z]
                            while due - age < margin + .5: due += PERIOD
                            if due < FIRST + PERIOD: due = FIRST + PERIOD      # the first cast is let go: only the second is answered
                            left = due - margin - age; have = a5 + sum(mean[q] for q in dealers if onE.get(q) == z)
                            small = [q for q in sorted(dealers, key=lambda q: mean[q]) if onE.get(q) not in e and mean[q] > 0]
                            if hp[z] > have * left and small and small[0] == d: onE[d] = z; tgt = z
                if e and rule == 'cost':
                    if onE.get(d) in e: tgt = onE[d]
                    elif d == dealers[0] or s not in asked:
                        asked.add(s)
                        for z in e:
                            if any(onE.get(q) == z for q in dealers): continue
                            fight = len(live); f = {q: mean[q] for q in dealers if onE.get(q) not in e and mean[q] > 0}
                            due = max(0, FIRST - (s - arr[z])) if s - arr[z] < FIRST else PERIOD - (s - arr[z] - FIRST) % PERIOD
                            def harm(l): return st.mean(15 * min(8, (1 + (l * v - due) // PERIOD) if l * v >= due else 0) for v in (.7, .85, 1, 1.15, 1.3))
                            opts = []
                            for q in itertools.chain.from_iterable(itertools.combinations(f, m) for m in range(len(f) + 1)):
                                F = sum(f[x] for x in q); live_ = min(60, hp[z] / max(1, a5 + F)); opts.append((harm(live_) + F * live_ / max(1, a5 + sum(f.values())) * .3 * fight, len(q), q))
                            for x in min(opts)[2]: onE[x] = z
                        if onE.get(d) in e: tgt = onE[d]
                if tgt == prio or tgt in live: give[tgt] += v
        for z in live:
            x = ar[z] + give[z]; q = min(x, hp[z]); hp[z] -= x; total += q
            if s < 34:
                first34 += q
                if z == sp: onsp34 += q
            if hp[z] <= 0: died[z] = s + 1; spDead = s + 1 if z == sp else spDead
    fin = 0
    for z in eff:
        if died.get(z, 0) is None: continue
        life = (died.get(z) or maxT) - arr[z]; fin += 0 if life < FIRST else 1 + int((life - FIRST) // PERIOD)
    sd = spDead or maxT; feast = sum(1 for k in range(12) if 7.9 + 25.7 * k + .0 < sd)
    loss = sum(rate(cr[z]['e'], lv) * max(0, (died.get(z) or maxT) - max(0, arr[z])) for z in cr if z in died and died[z] is not None or z not in died)
    others = [died[z] for z in cr if died.get(z) and cr[z]['e'] not in (245567,)]
    return dict(spirit=sd, second=sum(1 for z in eff if died.get(z, 0) is not None and (died.get(z) or maxT) - arr[z] >= FIRST + PERIOD), casts=fin, effigies=sum(1 for z in eff if died.get(z, 0) is not None), feast=feast, dps34=first34 / 34e3, onsp=onsp34 / 34e3, total=total / 1e6, end=max(others) if others else maxT, loss=loss)
def table(which, rules):
    print('%-50s %8s %8s %8s %8s %8s %8s %9s %8s %8s %8s' % ('', 'Spirit s', 'Effigies', 'casts', '2nd cast', 'Feasts', 'k/s 34 s', 'on Spirit', 'total M', 'stand s', 'cost %'))
    for name, kw in rules:
        q = [run(s, **kw) for s in which]; f = lambda k: st.mean(x[k] for x in q)
        print('%-50s %8.1f %8.2f %8.2f %8.2f %8.2f %8.0f %9.0f %8.0f %8.1f %8.1f' % (name, f('spirit'), f('effigies'), f('casts'), f('second'), f('feast'), f('dps34'), f('onsp'), f('total'), f('end'), 25 * f('loss') + 15 * f('casts')))
if __name__ == '__main__':
    use = [s for s in S if s['creatures'][s['spirit']]['dead'] < 125]
    half = [use[0::2], use[1::2]]
    rec = [st.mean(s['creatures'][s['spirit']]['dead'] for s in h) for h in half]
    print('stands', len(use), 'recorded Spirit life', [round(x, 1) for x in rec])
    rules = [('recorded targets', dict(rule='recorded')), ('most health', dict(rule='health')), ('one priority, every dealer to the Effigy', dict(rule='all to the Effigy')), ('one priority, none to the Effigy', dict(rule='none')), ('one priority, the Effigy against a second cast', dict(rule='shared')), ('one priority, the Effigy by cost', dict(rule='cost'))]
    for h, n in zip(half, ('tuning half', 'judging half')): print('--', n, len(h)); table(h, rules)
    print('-- tuning half, one parameter changed at a time'); table(half[0], [(str(kw), dict(rule='shared', **kw)) for kw in (dict(W=.04), dict(W=.16), dict(p=1), dict(p=4), dict(hold=1.25), dict(hold=2), dict(margin=0), dict(margin=2), dict(margin=3), dict(caster=0), dict(caster=.16))])
    first = [s for s in use if s['start'] < 100]
    print('-- first gathers', len(first)); table(first, rules)
