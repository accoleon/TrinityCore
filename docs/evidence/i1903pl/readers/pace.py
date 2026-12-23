"""pace.py: the party's real damage a second over the curve's (d1 times n^a, no cooldowns counted), by the creatures living in the fight and by the second after the stand."""
import base as B, statistics as S, collections as C, math
R = B.R
def go(sets):
    G = C.defaultdict(list); P = C.defaultdict(list); Q = C.defaultdict(list)
    for f in R.load(*sets):
        if f['o'].get('free') or f['deaths']: continue
        T = [l for l in f['life'].values() if l[2] in R.SEED]; d = f['d']; stand = max([l[0] for l in T if l[0] < d['proj_draw_s'] + 10] + [0]) + 4
        for s in range(int(stand), int(f['o']['fight_s'])):
            n = sum(1 for l in T if l[0] <= s < l[1])
            if n < 1: continue
            base = d['d1'] * n ** d['aoe_exp']; x = f['dmg'][s] if s < len(f['dmg']) else 0
            b = '1' if n == 1 else '2-4' if n < 5 else '5-7' if n < 8 else '8-11' if n < 12 else '12-15' if n < 16 else '16+'
            G[f['level'], b].append((x, base)); 
            t = s - stand; tb = '0-20' if t < 20 else '20-40' if t < 40 else '40+'
            if n >= 5: P['majors up' if d['burst_ready'] > .6 else 'majors down' if d['burst_ready'] < .1 else 'part', 'haste' if d['lust'] else '', tb].append((x, base))
    for D in (G, P):
        for k, v in sorted(D.items(), key=str): print(*k, f'| {len(v)} s | damage over the curve {sum(x for x, y in v) / sum(y for x, y in v):.2f} | {sum(x for x, y in v) / len(v) / 1e6:.2f} M/s')
for s in (('nb', 'mj'), ('no',)): print('==', '+'.join(s)); go(s)
F = R.load('no'); print(sorted({(round(f['d']['aoe_exp'], 2), round(f['d']['damage_mult'], 2), f['level']) for f in F})[:60])
