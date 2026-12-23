"""replay.py WORK SET...: the Insatiable Hunger casts left on every Starvation Effigy the party fought from the stand on and that came up away from its tank, had its dealers walked to it.
A dealer starts START s after it came up, runs 7 yd a second for the straight way times DETOUR less its reach (ranged: at least SIGHT yd of a way past 25 yd, where the ground hides the
creature) and then deals the median rate its spec had on an Effigy in the same sets. Casts end every 6 s from 6 s on. n=1..3: the nearest in seconds first. A member dead or more than 60 yd off is left out."""
import sys, statistics as S
sys.dont_write_bytecode = True
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import effigies as F
START, DETOUR, SIGHT, HP = float(os.environ.get("START", 1.5)), 1.18, 14.0, {24: 3.53e6, 20: 2.41e6}
W = sys.argv[1]; rows = []; rate = {}
for s in sys.argv[2:]:
    for P in F.mj.load(f'{W}/{s}'):
        E, O, ph, tk = F.read(P); m = P['mem']
        for u, q in E.items():
            if q['t'] is None: continue
            for g, h in q['whit'].items():
                w = m.get(g)
                if w and q['dead'] and q['dead'] - h > 3 and q['dmg'][w] > 5e5: rate.setdefault((w, int(P['lv'])), []).append(q['dmg'][w] / (q['dead'] - h))
            rows.append((s, P, q, m, tk, F.phase(ph, q['t'])))
med = {k: S.median(v) for k, v in rate.items()}
print('median damage a second on an Effigy:', {f'{a}+{b}': round(v / 1e3) for (a, b), v in med.items()}, 'n', {f'{a}+{b}': len(v) for (a, b), v in rate.items()})
tot = [0, 0, 0, 0, 0]
for s, P, q, m, tk, ph in rows:
    d = {g: F.math.dist(p, q['xy']) for g, p in q['pos'].items() if g in m}; lv = int(P['lv'])
    late = q['hit'] is None or q['hit'] - q['t'] > 3 or (q['dead'] or 1e9) - q['t'] > 20
    if ph == 'draw' or d.get(tk, 99) <= 16 or d.get(tk, 99) > 60 or not late: continue
    go = []
    for g, yd in d.items():
        r = med.get((m[g], lv))
        if g == tk or not r or yd > 60 or F.mj.role(m[g]) == 'healer': continue
        far = m[g].startswith('Ele')
        way = max(0, yd * DETOUR - 37 if yd < 25 else max(yd * DETOUR - 37, SIGHT)) if far else max(0, yd * DETOUR - 5)
        go.append((START + way / 7, r, m[g][:3]))
    go.sort(); left = []; hp = HP[lv]
    for n in (1, 2, 3):
        t = 0.0; h = hp
        while h > 0 and t < 90: t += .1; h -= sum(r * .1 for a, r, _ in go[:n] if t >= a)
        left.append((round(t, 1), int(t // 6)))
    had = len(q['casts']); tot[0] += 1; tot[1] += had
    for i in range(3): tot[2 + i] += min(left[i][1], had)
    print(s, P['s'], f"+{lv} t={q['t']:.0f} tank={d[tk]:.0f}yd hit={'-' if q['hit'] is None else round(q['hit'] - q['t'], 1)} casts={had} walk={[(w, round(a, 1)) for a, _, w in go]} life,casts with 1/2/3 dealers={left}")
print(f'{tot[0]} Effigies, casts {tot[1]}; left with 1/2/3 dealers {tot[2:]}')
