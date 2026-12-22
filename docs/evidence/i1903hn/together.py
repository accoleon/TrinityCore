"""together.py WAVE.pkl...: per party, seconds from the key's start until 90% of the pack that fights at the stand is within 8 yd of the tank
(stand_pack rows), the tank's speed in the 5 s after the turn back, its speed spells' age at the turn back, daze and slow auras."""
import pickle, sys, math, statistics as S
for f in sys.argv[1:]:
    P = pickle.load(open(f, 'rb')); T = []
    for s, p in sorted(P.items()):
        M = p['members']; tk = [g for g, v in M.items() if v == 'Brew'][0]; R = p['rows']
        w = lambda r: next((t for t, g, k, x, y, d in R if k == 'pull.chain' and d['result'] == r and 0 < t < 70), None)
        rg, st = w('regroup'), w('stand')
        if not rg or not st: print(s, 'no stand'); continue
        tg = next((t for t, g, k, x, y, d in R if k == 'pull.stand_pack' and t >= st and d['fighting'] and d['near'] >= .9 * d['fighting']), None)
        pos = [(t, x, y) for t, g, k, x, y, d in R if g == tk and x and rg <= t <= min(st, rg + 5)]
        yd = sum(math.dist(a[1:], b[1:]) for a, b in zip(pos, pos[1:])); sec = pos[-1][0] - pos[0][0] if len(pos) > 1 else 0
        sp = {d['name'] if 'name' in d else d['spell']: round(rg - t, 1) for t, g, k, x, y, d in R
              if (k == 'encounter.move_ability' and g == tk and d.get('kind') == 'self_speed' or k == 'encounter.gather_speed') and d['result'] == 'ok' and 0 < t <= rg}
        au = [d['spell'] for t, g, k, x, y, d in R if k == 'metrics.aura' and g == tk and rg - 5 <= t <= st and d['what'] == 'apply' and d['spell'] in (1604, 5116, 1715, 50259)]
        T.append(tg or 99)
        print(f"{s}: turn back {rg:.1f} stand {st:.1f} together {tg and round(tg, 1)} | {yd:.0f} yd in {sec:.1f} s = {yd / sec if sec else 0:.1f} yd/s | cast s before the turn back {sp} | daze or slow {au}")
    print(f, 'median together', S.median(T))
