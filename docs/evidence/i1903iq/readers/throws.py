"""throws.py NAME=FILE.pkl[:LABEL] ...: the throws 1234734 of Spoiled Supplies 1234233 on the healer and the dealers, with and without Toxic Spores 1234846 ticking or having ticked in the 6 s before: deaths within 0.3 s of a throw
or of a spore tick up to 3 s after one, by member and Supplies; then the raid cooldowns at the sixth bellow (seconds from it) and who was alive to give them."""
import pickle, sys, os, collections as C; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from members import ROLES, med, fisher
for a in sys.argv[1:]:
    name, f = a.split('='); f, _, lab = f.partition(':'); P = [p for p in pickle.load(open(f, 'rb')) if p['lab'].startswith(lab) and p['nth'] == 1]
    G = C.defaultdict(list); H = C.defaultdict(list)
    for p in P:
        for b in p['bel']:
            for s in p['M']:
                if s == 'Tank': continue
                t = sorted(e[0] for e in p['taken'] if e[1] == s and e[2] == 1234734 and b + 17 < e[0] < b + 38)
                if not t: continue
                sp = [e[0] for e in p['taken'] if e[1] == s and e[2] == 1234846 and t[0] - 6 <= e[0] <= t[-1] + .3]; d = any(m == s and t[0] <= x <= t[-1] + 3 for x, m in p['died'])
                late = b > 100; G[s, late].append((bool(sp), len(t), d)); H[late].append((bool(sp), len(t), d))
    print(f'\n== {name}: {len(P)} pulls; member-Supplies with a throw on it: with spores during the throws, deaths with and without')
    for late in (False, True):
        V = H[late]; a_ = [v for v in V if v[0]]; b_ = [v for v in V if not v[0]]
        print(f"  {'Supplies after 100 s' if late else 'Supplies before 100 s'}: {len(a_)} of {len(V)} with spores; dead {sum(v[2] for v in a_)} of {len(a_)} with, {sum(v[2] for v in b_)} of {len(b_)} without, p {fisher(sum(v[2] for v in a_), len(a_), sum(v[2] for v in b_), len(b_)):.3f}; throws a member {sum(v[1] for v in V) / max(len(V), 1):.2f} | by throws taken: " + ', '.join(f"{k}{'+' if k == 3 else ''} {'with' if w else 'without'} {sum(v[2] for v in V if min(v[1], 3) == k and v[0] == w)}/{sum(min(v[1], 3) == k and v[0] == w for v in V)}" for k in (1, 2, 3) for w in (True, False)))
        print('     ' + ', '.join(f"{s}: with spores {sum(v[0] for v in G[s, late])} of {len(G[s, late])}, dead {sum(v[2] for v in G[s, late])}" for s in ROLES[1:]))
    if len(P) > 20: continue
    for p in P:
        b = next((x for x in p['bel'] if 200 < x < 222), None)
        print(f"  {p['party']} raid cooldowns (s): " + ' '.join(f"{r}@{x:.0f}" for x, s, r in p['raid']) + f" | bellow 6 at {b and round(b)}, dead before it {[(s, round(x)) for x, s in p['died'] if b and x < b]}")
