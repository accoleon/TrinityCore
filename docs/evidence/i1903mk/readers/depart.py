#!/usr/bin/env python3
"""depart.py PARTY.json WORK [--rows]: the departure for the next pull asked again over the recorded trash fights, before and after the corrections.

A wave is first hits less than 8 s apart; the ones of a stretch of fighting in which a member died are left out from that death on. The puller departs earlier than it did
where the rows show that only a corrected rule kept it: an `overlap` that ended in `no_pull`, or `off_tank` while the creature nobody hits (in combat, never struck)
or a creature that never moves is all there is of it. Each such departure is let through only when `BotGatherProjection.h` of this tree (the reader project.cpp of
i1903ly) gives the fight of both at most 0.32, at most 11 creatures fight, and it is asked at every second the refusal stood. The next wave then begins after the walk
(its first hit came the median of the recorded overlaps' seconds after the departure) and everything behind it moves as much earlier.

`base` asks only what the projection refused in the archives' builds again, with the projection of this tree (it is in the base commit); `after` asks the corrected rules
too. The fights keep the recorded creatures and their recorded lives, stretched as n^0.45 of damage to n creatures stretches them. It shows the order, not the result: nobody
dies in it, no cooldown, stop or healing answers the larger fight."""
import collections as C, ctypes, json, statistics as st, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; LY = HERE.parents[1] / 'i1903ly/readers'; sys.path[:0] = [str(HERE), str(LY)]
import causes
import replay as ly
D = ctypes.c_double
AOE = 0.45


def lib(work):
    d = Path(work) / 'lib'; d.mkdir(parents=True, exist_ok=True); src = HERE.parents[3] / 'src/server/game/Bots'
    for h in ('BotGatherCasts.h', 'BotEnrageRules.h'): (d / h).write_text((src / h).read_text())
    t = (src / 'BotGatherProjection.h').read_text()
    for c in ('TANK_DEATHS', 'OTHER_DEATHS'): t = t.replace(f'constexpr double {c}', f'inline double {c}')
    (d / 'BotGatherProjection.h').write_text(t)
    (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
    subprocess.run(['g++', '-std=c++20', '-O2', '-shared', '-fPIC', '-DKIT', f'-I{d}', str(LY / 'project.cpp'), '-o', str(d / 'p.so')], check=True)
    L = ctypes.CDLL(str(d / 'p.so')); L.project.restype = D; return L


def chance(L, p, d, targets, draw):
    """targets: (health, entry, second it arrives, fights already). The tree's rows of this group."""
    k = ly.mult(p['level']) / ly.mult(24); K = ly.KIT['Blood']; H = ly.HEALER['Blood']
    T = [y for h, e, at, now in targets for y in (h, e, ly.SEED[e][0] * k, ly.SEED[e][1] * k, at, float(now))]
    f = [draw, d['d1'], d['aoe_exp'], 0.0, .5, d['burst_ready'], H[0] * 1.05e6, d['group_ready'], k]
    b = [1.0, 1.45e6, K[1], 1.0, *K[2:6], 0.0]
    for _ in range(4): b += [0.0, 1.0e6, H[1] / 4, d['other_own'], 0, 0, 0, H[2], 0]
    a = lambda v: (D * len(v))(*v); o = (D * 5)()
    return L.project(len(targets), a(T), 5, a(b), a(f), o), o[2]


def count(life, t): return sum(x[0] <= t < x[1] for x in life)


def model(ws, start):
    """The recorded fight with its waves at \a start: a creature lives as long as it takes to give it the share of the party's damage it got, n^(AOE - 1) of it a
    second beside n - 1 others. At the recorded starts it is the recorded fight. Combat seconds, creature-seconds, overlapping waves, what the entry rows' creatures take
    from the tank and the others."""
    ev = sorted((start[i], i) for i in range(len(ws))); t = ev[0][0]; live = []; sec = cs = over = loss = 0.0; j = 0
    while j < len(ev) or live:
        while j < len(ev) and ev[j][0] <= t:
            over += any(x[1] <= t for x in live) and j > 0; live += [[work, at + t, e] for work, at, e in ws[ev[j][1]]['c']]; j += 1
        if not live: t = ev[j][0]; continue
        up = [x for x in live if x[1] <= t]; sec += .5; cs += .5 * len(up)
        for x in up:
            if x[2] in ly.SEED: loss += .5 * (ly.SEED[x[2]][0] * ly.KIT['Blood'][0] + ly.SEED[x[2]][1])
            x[0] -= .5 * len(up) ** (AOE - 1)
        live = [x for x in live if x[0] > 0]; t += .5
    return sec, cs, over, loss


def main():
    ps = json.load(open(sys.argv[1])); L = lib(sys.argv[2]); rows = '--rows' in sys.argv; tot = C.defaultdict(lambda: C.Counter())
    # the seconds from an overlap's departure to the first hit on what it brings, of those that opened
    lag = []
    for p in ps:
        for i, (t, ty, q) in enumerate(p['rows']):
            if ty == 'leftover' and q['result'] == 'overlap':
                nx = next((r for r in p['rows'][i + 1:] if r[1] in ('pull', 'leftover') and r[2]['result'] in ('pulling', 'no_pull')), None)
                h = min((v[1] for v in p['life'] if v[1] > t + .5), default=None)
                if nx and nx[2]['result'] == 'pulling' and h and h - t < 30: lag.append(h - t)
    LAG = st.median(lag); print(f'departure to first hit, {len(lag)} recorded overlaps: median {LAG:.1f} s')
    for p in ps:
        ent = lambda k: int(k.split('-')[-2])
        trash = causes.trash_of(p); keep = []
        for a, b in causes.stretches(trash):
            dead = min([t for t, g in p['dead'] if a <= t <= b], default=1e9); keep += [v for v in trash if a <= v[1] <= b and v[1] < dead]
        if len(keep) < 2: continue
        ws = []
        for v in sorted(keep, key=lambda v: v[1]):
            if ws and v[1] - ws[-1]['last'] < 8: ws[-1]['last'] = v[1]; ws[-1]['v'].append(v)
            else: ws.append(dict(t=v[1], last=v[1], v=[v]))
        old = [w['t'] for w in ws]; spans = [(v[1], max(v[2], v[1] + .5)) for v in keep]
        for w in ws:
            w['c'] = []
            for v in w['v']:
                x = v[1]; work = 0.0
                while x < max(v[2], v[1] + .5): work += .5 * max(1, count(spans, x)) ** (AOE - 1); x += .5
                w['c'].append((work, v[1] - w['t'], ent(v[0])))
        sec = sum(b - a for a, b in causes.stretches(keep)); R = p['rows']; dec = [(t, q) for t, ty, q in R if ty == 'capacity' and q['result'] == 'decide']
        for name in ('recorded', 'base', 'after'):
            new = depart(L, p, ws, keep, R, dec, LAG, name, tot, rows); m = model(ws, new); T = tot[p['level'], name]
            for k, v in zip(('sec', 'cs', 'over', 'loss'), m): T[k] += v
            T['waves'] += len(ws) - 1
    for l in (24, 20):
        r = tot[l, 'recorded']
        for n in ('recorded', 'base', 'after'):
            T = tot[l, n]; print(f"+{l} {n:9} waves overlapping {T['over'] / T['waves']:.2f} of {T['waves']}, creatures per combat second {T['cs'] / T['sec']:.2f}, combat {T['sec']:.0f} s, projected loss {T['loss'] / T['sec'] / 1e3:.0f}k a combat second ({T['loss'] / T['sec'] / (r['loss'] / r['sec']) - 1:+.0%}), in all {T['loss'] / r['loss'] - 1:+.0%};", {k: round(v, 2) for k, v in T.items() if k not in ('sec', 'cs', 'over', 'loss', 'waves')})


def depart(L, p, ws, keep, R, dec, LAG, name, tot, rows):
    ent = lambda k: int(k.split('-')[-2]); old = [w['t'] for w in ws]; gain = [0.0] * len(ws); T = tot[p['level'], name]
    if name == 'recorded': return old
    for i in range(len(ws) - 1):
        nx = ws[i + 1]; best = None
        for j, (t, ty, q) in enumerate(R):
            if ty != 'leftover' or not ws[i]['t'] + 5 <= t < nx['t'] - LAG: continue
            e = next((r[0] for r in R[j + 1:] if r[1] == 'leftover'), p['end']); alive = [v for v in keep if v[1] <= t < v[2]]
            if not alive: continue
            why = None
            if q['result'] == 'overlap' and next((r[2]['result'] for r in R[j + 1:] if r[1] == 'leftover'), '') == 'no_pull': why = 'pack kept'; e = t + .5
            elif q['result'] == 'refused' and q['why'] in ('off_tank', 'off_tank,fought_short'):
                if q['creatures'] - q['off_tank'] >= sum(ent(v[0]) != 245567 for v in alive) or all(ent(v[0]) == 245567 for v in alive): why = 'off_tank'
            elif q['result'] == 'refused' and q['why'].split(',')[0].endswith(':projection'): why = 'projection'
            if not why or (name == 'base' and why != 'projection'): continue
            d = [q for tt, q in dec if tt <= t]
            if not d or any(t <= x <= nx['t'] for x, g in p['dead']) or nx['t'] - t > 180: continue
            x = t
            while x < min(e, nx['t'] - LAG):
                left = [(max(1e5, sum(a for s, a in v[4] if s > x)), ent(v[0]), 0.0, 1) for v in keep if v[1] <= x < v[2] and ent(v[0]) in ly.SEED]
                come = [(v[3], ent(v[0]), LAG + v[1] - nx['t'], 0) for v in nx['v'] if ent(v[0]) in ly.SEED]
                if left and come and len(left) + len(come) <= 11:
                    c, kill = chance(L, p, d[-1], left + come, LAG + max(z[2] - LAG for z in come) + 4)
                    if c <= .32 and kill > 0: best = (x, why, c, len(left), len(come)); break
                    T['asks over the limit'] += 1
                x += 1.0
            if best: break
        if best:
            gain[i + 1] = nx['t'] - (best[0] + LAG); T['departures ' + best[1]] += 1; T['chance'] += best[2]
            if rows and name == 'after': print(p['run'], p['level'], f"leaves {best[0]:.0f}s for the wave of {nx['t']:.0f}s, {gain[i + 1]:.0f} s earlier, {best[1]}, chance {best[2]:.2f}, {best[3]} live and {best[4]} come")
    new = list(old); s = 0.0
    for i in range(len(ws)): s += max(0.0, gain[i]); new[i] = old[i] - s
    return new


if __name__ == '__main__': main()
