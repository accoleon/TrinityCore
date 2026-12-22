"""replay_diff.py ALL.pkl OUTDIR: the two planners in the model of replay.cpp beside the recording: who steps and when, the spores' ticks after each bellow, the health each member meets it with and is left with (the recording's own values with
the recorded spores taken out and the model's put in), members left at nothing, seconds away, bursts; and the same for the window from the first throw 1234734 of Spoiled Supplies to 3 s after the last."""
import pickle, sys, os, collections as C, statistics as st
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import members as X
P = pickle.load(open(sys.argv[1], 'rb')); R = X.records(P); ROLES = X.ROLES; TICK = {'Tank': .033, 'Healer': .097, 'Arms': .11, 'Outlaw': .105, 'Feral': .10}; med = lambda v: st.median(v) if v else float('nan')
rec = {}; VS = sys.argv[3:] or ['old', 'new']
for r in R:
    p = P[r['pull']]; b = min(range(len(p['bel'])), key=lambda i: abs(p['bel'][i] - r['t'])); aft = sum(1 for e in p['taken'] if e[1] == r['s'] and e[2] == 1234846 and r['t'] < e[0] <= r['t'] + 8); bef = sum(1 for e in p['taken'] if e[1] == r['s'] and e[2] == 1234846 and r['t'] - 3 < e[0] <= r['t']); rec[r['pull'], b, r['s']] = (r, aft, bef)
thr = {}
for i, p in enumerate(P):
    for b, z in enumerate(p['bel'][1:]):
        s0 = z - 17.4; s1 = s0 + 7.5
        for s in p['M']:
            v = [h for x, h in p['hp'][s] if s0 - .1 <= x <= s1]
            if not v or any(m == s and x < s0 for x, m in p['died']): continue
            c = lambda lo, hi: sum(1 for e in p['taken'] if e[1] == s and e[2] == 1234846 and lo < e[0] <= hi); thr[i, b, s] = (min(v), c(s0, s1), c(s0 - 3, s0))
def throws(name, H):
    for lab, f in (('throws before bellows 3 to 5', lambda k: 1 <= k <= 3), ('before bellow 6', lambda k: k == 4), ('before bellows 7, 8', lambda k: k in (5, 6))):
        v = [h for h in H if f(h[0])]; o = [h for h in v if h[1] != 'Tank']
        print(f"  {lab}: " + ', '.join(f"{s} {st.mean(h[2] for h in v if h[1] == s):.2f} ticks, at 0 {sum(h[3] <= 0 for h in v if h[1] == s) / sum(h[1] == s for h in v):.1%}" for s in ROLES) + f" | dealers and healer at 0: {sum(h[3] <= 0 for h in o) / len(o):.1%}")
def show(name, H, S, A, B, n):
    print(f"\n== {name}")
    if S: tot = sum(len(v) for v in S.values()); print('  steps: ' + ', '.join(f"{s} {len(S[s]) / tot:.0%} at {med(S[s]):.1f} s" for s in ROLES) + (f"; seconds away a pull: " + ', '.join(f"{s} {A[s] / n:.0f}" for s in ROLES) if A else '') + f"; bursts {B / n:.2f} a pull")
    for lab, f in (('bellows 3 to 5', lambda k: 2 <= k <= 4), ('bellow 6', lambda k: k == 5), ('bellows 7, 8', lambda k: k in (6, 7))):
        row = []
        for s in ROLES:
            v = [h for h in H if h[1] == s and f(h[0])]
            if v: row.append(f"{s} {sum(h[2] > 0 for h in v) / len(v):.0%} ({st.mean(h[2] for h in v):.2f} ticks), meets it {st.mean(h[3] for h in v):.2f}, left {med([h[4] for h in v]):.2f}, at 0 {sum(h[4] <= 0 for h in v) / len(v):.0%}")
        print(f'  {lab}: ' + ' | '.join(row))
        v = [h for h in H if f(h[0])]; print(f"      all: {sum(h[2] > 0 for h in v) / max(1, len(v)):.0%} carry, at 0 {sum(h[4] <= 0 for h in v) / max(1, len(v)):.1%}, dealers and healer at 0: {sum(h[4] <= 0 for h in v if h[1] != 'Tank') / max(1, sum(h[1] != 'Tank' for h in v)):.1%}")
S = C.defaultdict(list)
for p in P:
    for m in p['mush'].values():
        if m['at']: S[m['by']].append(m['at'] - m['grown'])
show('recorded', [(b, s, a, min(1, r['hp']), r['low']) for (i, b, s), (r, a, q) in rec.items()], S, None, sum(any(x < p['dur'] - 1 for x in p['bursts']) for p in P), len(P)); throws('recorded', [(b, s, a, l) for (i, b, s), (l, a, q) in thr.items()])
show('no spores at all, the floor', [(b, s, 0, min(1, r['hp'] + q * TICK[s]), (r['low'] if r['low'] > 0 else -.1) + (a + q) * TICK[s]) for (i, b, s), (r, a, q) in rec.items()], None, None, 0, 1); throws('', [(b, s, 0, (l if l > 0 else -.1) + (a + q) * TICK[s]) for (i, b, s), (l, a, q) in thr.items()])
for v in VS:
    S = C.defaultdict(list); A = C.Counter(); B = 0; H = []; T = []; runs = set()
    for l in open(f'{sys.argv[2]}/{v}.txt'):
        w = l.split(); runs.add((w[1], w[2]))
        if w[0] == 'STEP': S[w[4]].append(float(w[5]))
        elif w[0] == 'BURST': B += 1
        elif w[0] == 'AWAY': A[w[3]] += float(w[4])
        elif w[0] == 'THROW':
            k = (int(w[1]), int(w[3]), w[4])
            if k in thr: l_, a, q = thr[k]; t = TICK[w[4]]; T.append((k[1], k[2], int(w[5]), (l_ if l_ > 0 else -.1) + (a + q - int(w[5]) - int(w[6])) * t))
        else:
            k = (int(w[1]), int(w[3]), w[4])
            if k in rec: r, a, q = rec[k]; t = TICK[w[4]]; a2, q2 = int(w[5]), int(w[6]); H.append((k[1], k[2], a2, min(1, r['hp'] + (q - q2) * t), (r['low'] if r['low'] > 0 else -.1) + (a + q - a2 - q2) * t))
    show({'old': 'model, before', 'new': 'model, after'}.get(v, v), H, S, A, B, len(runs)); throws(v, T)
