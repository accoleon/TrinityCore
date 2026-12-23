"""draw.py: the damage the party deals before the projection's stand, where the projection gives it none on a drawn creature; and after the stand against the whole projected pace (majors, haste) by creatures."""
import base as B, statistics as S, collections as C
R = B.R
def over(d, t):
    g = .5; r = d['burst_ready'] if t < 20 else .34
    return (1 + g * r) / (1 + g * .34) * (1.3 if d['lust'] and t < 40 else 1)
for sets in (('nb', 'mj'), ('no',)):
    G = C.defaultdict(list); D = C.defaultdict(list)
    for f in R.load(*sets):
        if f['o'].get('free') or f['deaths']: continue
        T = R.targets(f); d = f['d']; drawn = [t[5] for t in T if not t[6]]
        if not drawn: continue
        stand = max(13.0, max(drawn) + 4); hp = sum(t[0] for t in T); beside = any(t[6] for t in T)
        D[R.band(R.size(f)), 'beside' if beside else 'alone'].append((stand, sum(f['dmg'][:int(stand)]), hp, sum(1 for x in f['dmg'][:int(stand)] if x > 3e5)))
        L = [l for l in f['life'].values() if l[2] in R.SEED]
        for s in range(int(stand), int(f['o']['fight_s'])):
            n = sum(1 for l in L if l[0] <= s < l[1])
            if n and s < len(f['dmg']): G['1-4' if n < 5 else '5-7' if n < 8 else '8-11' if n < 12 else '12-15' if n < 16 else '16+', bool(d['lust'] and s - stand < 40)].append((f['dmg'][s], d['d1'] * n ** d['aoe_exp'] * over(d, s - stand)))
    print('==', '+'.join(sets))
    for k, v in sorted(D.items()): print(*k, f'| gathers {len(v)} | stand at {S.mean(x[0] for x in v):.0f} s | struck before it {sum(x[1] for x in v) / sum(x[2] for x in v):.0%} of the health | seconds with damage {S.mean(x[3] for x in v):.0f}')
    for k, v in sorted(G.items()): print(*k, f'| {len(v)} s | seen over projected {sum(a for a, b in v) / sum(b for a, b in v):.2f}')
