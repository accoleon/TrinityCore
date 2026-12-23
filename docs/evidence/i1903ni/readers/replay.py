"""replay.py OURS.pkl [PARTY]: the healer's recorded heals around each Hearty Bellow given to the member the corrected choice names, over the recorded damage.

For 12 s before the bellow's strike to 11 s after it every member's health is walked over the recorded hits and heals. In the second walk each Flash of
Light, Word of Glory, Holy Light and Holy Shock goes to the member with the highest urgency: projected missing health + half of the missing health
+ 5 points for the tank and the healer, the projection being the recorded one with the strike whole instead of a tenth of the cast when it lands within
2.5 s of the choice. Both walks keep the recorded damage and absorbs; the healer's spells, their times and amounts stay as recorded."""
import sys, pickle, bisect, collections as C, statistics as S
O = pickle.load(open(sys.argv[1], 'rb')); PARTY = sys.argv[2] if len(sys.argv) > 2 else 'b'; BELLOW = 1235125; MOVED = {19750, 85673, 82326, 25914}
tot = C.Counter(); low = C.defaultdict(list); at = C.defaultdict(list)
def net(e): return max(0, e[6]['health_removed'] - (e[6].get('own_absorbed') or 0))
for p in O:
    if not p['party'].startswith(PARTY): continue
    ev = p['ev']; ng = {n: g for g, n in p['names'].items()}; tank = [g for g, v in p['mem'].items() if v[1] == 'tank'][0]; healer = [g for g, v in p['mem'].items() if v[1] == 'healer'][0]
    mx = {}
    for e in ev:
        if e[3] == 'done' and e[6].get('target') in ng and e[6].get('target_max_hp'): mx[ng[e[6]['target']]] = e[6]['target_max_hp']
    proj = C.defaultdict(list); dec = []
    for e in ev:
        if e[1] == healer and e[3] == 'projection': proj[ng[e[6]['member']]].append((e[0], e[6]['now_pct'], e[6]['projected_pct'], e[6]['loss_pct']))
        if e[1] == healer and (e[2], e[3]) == ('heal', 'cast'): dec.append((e[0], e[6]['spell'], ng.get(e[6]['target'])))
    strikes = []
    for e in ev:
        if e[3] == 'taken' and e[6]['spell'] == BELLOW and e[1] in p['mem'] and (not strikes or e[0] - strikes[-1] > 25): strikes.append(e[0])
    for s in strikes:
        a, b = s - 12, s + 11; hp = {}
        for g in p['mem']:
            v = [r for r in proj[g] if r[0] <= a + .7]
            if v and a - v[-1][0] < 6: hp[g] = v[-1][1]
        hit = {g: 100 * sum(net(e) for e in ev if e[3] == 'taken' and e[1] == g and e[6]['spell'] == BELLOW and s - .1 <= e[0] < s + .6) / mx.get(g, 1e6) for g in hp}
        acts = []
        for e in ev:
            if not a < e[0] < b: continue
            if e[3] == 'taken' and e[1] in hp: acts.append((e[0], 'd', e[1], 100 * net(e) / mx.get(e[1], 1e6), 0))
            elif (e[2], e[3]) == ('heal', 'done') and ng.get(e[6].get('target')) in hp:
                g = ng[e[6]['target']]; own = e[1] == healer and e[6]['spell'] in MOVED and not e[6].get('periodic'); acts.append((e[0], 'h', g, 100 * e[6]['amount'] / mx.get(g, 1e6), e[6]['spell'] if own else 0))
        acts.sort(key=lambda x: x[0]); res = []
        for new in (0, 1):
            h = dict(hp); dead = {}; lo = {}; strike = {}
            for t, k, g, q, spell in acts:
                if t >= s - .05 and not strike: strike = dict(h)
                if k == 'h' and spell and new:
                    d = [x for x in dec if x[1] == spell and x[2] == g and t - 3.2 < x[0] <= t + .1]
                    if d:
                        w = d[-1][0]; best = None
                        for m in h:
                            if m in dead: continue
                            r = [r for r in proj[m] if r[0] <= w + .2]
                            if not r: continue
                            loss = r[-1][3]
                            if w < s <= w + 2.5: loss = max(loss, hit.get(m, 0))
                            u = 100 - max(0, h[m] - loss) + .5 * (100 - h[m]) + 5 * (m in (tank, healer))
                            if best is None or u > best[0]: best = (u, m)
                        if best: q = q * mx.get(g, 1e6) / mx.get(best[1], 1e6); g = best[1]
                if g in dead: continue
                if k == 'h': h[g] = min(100, h[g] + q)
                else:
                    h[g] -= q; lo[g] = min(lo.get(g, 100), h[g])
                    if h[g] <= 0: dead[g] = t
            res.append((strike or dict(h), lo, dead))
        n = lambda g: str(p['mem'][g][2])
        print(p['party'], p['enc'], f'{s:6.1f}', '| at the strike', ' '.join(f"{n(g)}:{res[0][0].get(g,0):.0f}>{res[1][0].get(g,0):.0f}" for g in hp), '| lowest', ' '.join(f"{n(g)}:{max(0,res[0][1].get(g,100)):.0f}>{max(0,res[1][1].get(g,100)):.0f}" for g in hp), '| dead', [n(g) for g in res[0][2]], '>', [n(g) for g in res[1][2]])
        for i in (0, 1):
            tot[i, 'dead'] += len(res[i][2]); tot['bellows'] += i
            at[i].append(min(v for g, v in res[i][0].items() if g not in res[i][2] or res[i][2][g] >= s)) if any(g not in res[i][2] or res[i][2][g] >= s for g in res[i][0]) else None
print('bellows', tot['bellows'], 'deaths in the windows, recorded choice', tot[0, 'dead'], 'corrected choice', tot[1, 'dead'], '; lowest living member at the strike, median', round(S.median(at[0])), '>', round(S.median(at[1])))
