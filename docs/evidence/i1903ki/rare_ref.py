"""The rarer defensive talents in logged Brewmasters.  usage: rare_ref.py wcl-talents.json"""
import json, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); q = lambda v: [round(x, 3) for x in st.quantiles(v, n=10)] if len(v) > 3 else v
print('off hand held', sum(1 for r in o if len(r['gear']) > 16 and r['gear'][16]), 'of', len(o))
share, size, ox, noox, nr, nrt, tr, trn, ss, ssn, cp, cpr, rjw, rjd, bw, oxs = [], [], [], [], [], [], [], [], [], [], [], [], [], [], [], C.Counter()
cel = C.Counter(); per_stack = []; chdur = []
for r in o:
    e = r['ev']; T = set(r['talents']); vers = 1 + r['ci']['versatilityDamageDone'] / 5400
    ap = sorted((x['timestamp'], x['attackPower']) for x in e['casts'] if x.get('attackPower')); at = [a[0] for a in ap]
    AP = lambda t: ap[max(0, bisect.bisect_right(at, t) - 1)][1]
    tick = sorted((x['timestamp'], x.get('unmitigatedAmount') or x['amount'] + x.get('absorbed', 0) + x.get('mitigated', 0), x.get('hitPoints', 0) / max(1, x.get('maxHitPoints', 1))) for x in e['taken'] if x['abilityGameID'] == 124255); tt = [t[0] for t in tick]
    bf = lambda i: sorted((x['timestamp'], x['type'], x.get('stack', 1)) for x in e['buffs'] if x['abilityGameID'] == i)
    if 1262628 in T:
        A = [x for x in e['heal'] if x['abilityGameID'] == 1263631 and x['type'] == 'absorbed']; runs = [b for b in bf(1263631) if b[1] in ('applybuff', 'refreshbuff')]; ty = C.Counter((x['type'], x.get('extraAbilityGameID')) for x in A); print('Awakening Spirit events', ty, 'buff', C.Counter(b[1] for b in bf(1263631)))
        for x in A:
            i = bisect.bisect_left(tt, x['timestamp'] - 20)
            if i < len(tt) and abs(tt[i] - x['timestamp']) <= 20 and tick[i][1]: share.append(x['amount'] / tick[i][1])
        g = [b[0] for b in runs]
        for a, b in zip(g, g[1:] + [9e12]): s = sum(x['amount'] for x in A if a <= x['timestamp'] < b); size.append(s / AP(a) / vers)
    if 455068 in T:
        spend = [b[0] for b in bf(455071) if b[1] in ('removebuffstack', 'removebuff')]; oxs.update(b[1] for b in bf(455071))
        for x in e['taken']:
            if x['abilityGameID'] == 124255 or not x.get('hitPoints'): continue
            tot = x['amount'] + x.get('absorbed', 0) + x.get('overkill', 0); before = x['hitPoints'] + x['amount']
            (ox if any(abs(s - x['timestamp']) <= 30 for s in spend) else noox).append((tot / before, x['amount'] / max(1, tot)))
    if 1241097 in T:
        b = bf(1241109); val = 0; tl = []
        for t, ty, s in b: val = 0 if ty == 'removebuff' else s; tl.append((t, val))
        tlt = [x[0] for x in tl]; H = [x for x in e['heal'] if x['abilityGameID'] == 1241109]; nrt += [(b_['timestamp'] - a['timestamp']) / 1000 for a, b_ in zip(H, H[1:])]
        for x in H:
            i = bisect.bisect_left(tlt, x['timestamp'] - 5) - 1; s = tl[i][1] if i >= 0 else 0; v = (x['amount'] + x.get('overheal', 0)) / x['attackPower'] / vers / (2 if x['hitType'] == 2 else 1); hp = (x['hitPoints'] - x['amount']) / x['maxHitPoints']
            if s: per_stack.append((s, v / s / (1 + .8 * (1 - hp))))
    def around(ts, keep=lambda t: True):
        out = []
        for t in ts:
            i = bisect.bisect_right(tt, t)
            if 1 <= i < len(tt) and tt[i] - tt[i - 1] < 700 and tick[i - 1][1] and keep(t): out.append((tick[i][1] / tick[i - 1][1], (tick[i - 1][1] - tick[i][1]) * 20 / AP(t) / vers, tick[i - 1][2]))
        return out
    hits = sorted(x['timestamp'] for x in e['taken'] if x['abilityGameID'] != 124255); brew = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] in (119582, 121253, 205523, 322729, 322109)]
    calm = lambda t, b=brew: not any(tt[max(0, bisect.bisect_right(tt, t) - 1)] <= h <= tt[min(len(tt) - 1, bisect.bisect_right(tt, t))] for h in hits[max(0, bisect.bisect_left(hits, t - 700)):bisect.bisect_left(hits, t + 700)])
    sp = [x['timestamp'] for x in e['heal'] if x['abilityGameID'] in (124507, 178173)]
    if 393357 in T: tr += [v[0] for v in around(sp, lambda t: calm(t) and not any(abs(b - t) < 700 for b in brew))]
    if 387625 in T: ss += [(v[1], v[2]) for v in around([x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 205523], lambda t: calm(t) and sum(abs(b - t) < 700 for b in brew) == 1)]
    if 280515 in T:
        for t in [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 119582]: pass
    if 386965 in T:
        b = bf(386963); cp += [x['timestamp'] for x in e['dmg'] if x['abilityGameID'] == 386959]; print('Charred Passions buff', C.Counter(x[1] for x in b))
        for x in e['dmg']:
            if x['abilityGameID'] == 386959:
                m = [y for y in e['dmg'] if y['abilityGameID'] in (205523, 107270) and abs(y['timestamp'] - x['timestamp']) <= 60 and y['targetID'] == x['targetID'] and x.get('targetInstance') == y.get('targetInstance')]
                if m and m[0]['amount']: cpr.append((x['amount'] / (2 if x['hitType'] == 2 else 1)) / m[0]['amount'])
    if 1263353 in T:
        br = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] in (119582, 1241059, 322507, 115203, 115399)]; ap_ = [b[0] for i in (1263641, 325190) for b in bf(i) if b[1] in ('applybuff', 'refreshbuff')]
        cel['brews'] += len(br); cel['flames'] += len(ap_); cel['fire hits'] += sum(1 for x in e['dmg'] if x['abilityGameID'] == 1263667)
    if 116847 in T: rjw += [b['timestamp'] - a['timestamp'] for a, b in zip([x for x in e['dmg'] if x['abilityGameID'] == 148187], [x for x in e['dmg'] if x['abilityGameID'] == 148187][1:]) if b['timestamp'] > a['timestamp']]
print('Awakening Spirit: absorbed over the tick', q(share), len(share), 'absorbed a buff over attack power', q(size), len(size))
f = lambda v: [(lo, sum(1 for a in v if lo <= a[0] < hi), round(st.median([a[1] for a in v if lo <= a[0] < hi]), 3)) for lo, hi in ((0, .1), (.1, .2), (.2, .4), (.4, .6), (.6, .8), (.8, 1.5), (1.5, 9)) if any(lo <= a[0] < hi for a in v)]
print('Ox Stance', oxs, 'by hit over health before: (from, hits, share not staggered or absorbed) with a charge spent', f(ox), 'without', f(noox))
print("Niuzao's Resolve: s between ticks", q(nrt), 'a stack over attack power, missing health taken out', q([v for _, v in per_stack]), 'stacks', C.Counter(s for s, _ in per_stack))
print('Tranquil Spirit: next tick over the last, a sphere between, nothing else', q(tr), len(tr)); print('Staggering Strikes: cleared over attack power', [(lo, len(v), round(st.median(v), 2)) for lo in (0, .3, .5, .7, .9) for v in [[a for a, h in ss if lo <= h < lo + .2 + .1 * (lo == 0)]] if v])
print('Charred Passions over the kick that caused it', q(cpr), len(cpr)); print('Celestial Flames', dict(cel)); print('Rushing Jade Wind ms between ticks', q(rjw))
