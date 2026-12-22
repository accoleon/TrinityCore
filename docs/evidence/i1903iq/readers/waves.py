"""waves.py NAME=FILE.pkl[:LABEL] ...: first pulls of each wave side by side: result, first death, who carries Toxic Spores 1234846 into each bellow and who dies within 8 s of it, mushrooms left to burst,
who steps and when, the seconds from a member's order to its step (the way there only), damage a second of the party. Eight pulls a wave: counts, not rates."""
import pickle, sys, statistics as st, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from members import records, ROLES, med
for a in sys.argv[1:]:
    name, f = a.split('='); f, _, lab = f.partition(':')
    P = [p for p in pickle.load(open(f, 'rb')) if p['lab'].startswith(lab) and p['nth'] == 1]; R = records(P); N = len(P)
    first = [min((x for x, s in p['died'] if x > 0), default=None) for p in P]
    print(f"\n== {name}: {N} pulls, {sum(p['res'] == 'kill' for p in P)} kills, durations {sorted(round(p['dur']) for p in P)}")
    print(f"  first death (s; None: nobody died): {sorted((round(x) if x else None for x in first), key=lambda x: x or 999)}; deaths a pull {[len(p['died']) for p in P]}; pulls with the healer dead before 200 s: {sum(any(s == 'Healer' and x < 200 for x, s in p['died']) for p in P)}")
    for n in range(3, 9):
        V = [r for r in R if r['n'] == n]
        if V: print(f"  bellow {n}: carry " + ', '.join(f"{s} {sum(r['stacks'] > 0 for r in V if r['s'] == s)}/{sum(r['s'] == s for r in V)}" for s in ROLES) + f" | dead within 8 s, with spores {sum(r['died'] for r in V if r['stacks'])} of {sum(r['stacks'] > 0 for r in V)}, without {sum(r['died'] for r in V if not r['stacks'])} of {sum(not r['stacks'] for r in V)}: " + ' '.join(f"{r['s']}{'+' if r['stacks'] else '-'}" for r in V if r['died']) + f" | raid cooldown in {len({r['pull'] for r in V if r['raid']})}")
    V = [r for r in R if r['n'] >= 3]; print('  bellows 3 and later, all: ' + ', '.join(f"{s} {sum(r['stacks'] > 0 for r in V if r['s'] == s)}/{sum(r['s'] == s for r in V)}" for s in ROLES))
    M = [m for p in P for m in p['mush'].values()]; S = {s: [m for m in M if m['by'] == s and m['at']] for s in ROLES}; T = sum(map(len, S.values()))
    way = lambda m, s: next((m['at'] - x for x, _, w, state, *_ in m['orders'] if w == s and state == 'issued'), None)
    print(f"  mushrooms {len(M)}, left to burst (Putrid Burst times) {sum(len(p['bursts']) for p in P)}; steps: " + ', '.join(f"{s} {len(v) / T:.0%} at {med([m['at'] - m['grown'] for m in v]):.1f} s" for s, v in S.items()))
    print('  seconds from order to step, a minute of the pull: ' + ', '.join(f"{s} {60 * sum(way(m, s) or 0 for m in S[s]) / sum(p['dur'] for p in P):.1f}" for s in ROLES))
    for lo, hi in ((0, 120), (120, 200)):
        d = [sum(x[2] for x in p['dmg'] if lo <= x[0] < hi) / (hi - lo) for p in P if p['dur'] > hi]
        print(f"  damage a second {lo}-{hi} s: median {med(d) / 1e3:.0f}k, " + ', '.join(f"{s} {med([sum(x[2] for x in p['dmg'] if x[1] == s and lo <= x[0] < hi) / (hi - lo) for p in P]) / 1e3:.0f}k" for s in ROLES))
