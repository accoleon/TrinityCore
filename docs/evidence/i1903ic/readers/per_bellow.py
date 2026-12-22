"""per_bellow.py PULLS.pkl: every bellow of the recorded pulls with at most one member dead going in, by its number."""
import sys; from common import *
R = C.defaultdict(list)
for P in load(sys.argv[1]):
    for b in bellows(P):
        if b['dead_before'] <= 1 and len(b['m']) >= 4: R[b['n']].append((P, b))
med = lambda v: st.median(v) if v else float('nan')
print('share of maximum health, median over members but the tank; ready/standing: of the members with that defensive (Astral Shift, Die by the Sword, Barkskin or Survival Instincts, Feint)')
print(f"{'n':>2} {'pulls':>5} {'death<9s':>8} {'raid cd':>8} | {'before':>6} {'<70%':>5} {'hit raw':>7} {'hit':>5} {'bellow 10s':>10} {'other 10s':>9} {'lasting/s':>9} {'lowest':>6} | big own standing / ready before / neither | death rate with raid cd, without")
for n in sorted(R):
    r = R[n]; M = [(s, m) for P, b in r for s, m in b['m'].items() if s != 'Brew']
    big = [(any(m['stands'][k] for k in BIG[s]), any(m['ready'][k] for k in BIG[s])) for s, m in M]
    wi = [any(m['died'] for m in b['m'].values()) for P, b in r if b['raid']]; wo = [any(m['died'] for m in b['m'].values()) for P, b in r if not b['raid']]
    print(f"{n:>2} {len(r):>5} {sum(wi)+sum(wo):>8} {len(wi):>8} | {med([m['before'] for s,m in M]):6.2f} {sum(m['before']<.7 for s,m in M)/len(M):5.2f} {med([m['hit_orig'] for s,m in M]):7.2f} {med([m['hit_taken'] for s,m in M]):5.2f} {med([m['bellow'] for s,m in M]):10.2f} {med([m['other'] for s,m in M]):9.2f} {med([m['lasting'] for s,m in M]):9.3f} {med([m['low'] for s,m in M]):6.2f} | {sum(a for a,_ in big)/len(big):.2f} / {sum(b and not a for a,b in big)/len(big):.2f} / {sum(not a and not b for a,b in big)/len(big):.2f} | {sum(wi)} of {len(wi)}, {sum(wo)} of {len(wo)}")
print('\nper member: big own defensive standing share, taken share of the raw hit (damage and absorbed counted), deaths')
for n in sorted(R):
    if len(R[n]) < 5: continue
    for s in ('Resto', 'Arms', 'Outlaw', 'Feral', 'Brew'):
        v = [b['m'][s] for P, b in R[n] if s in b['m']]
        if v: print(f"  {n} {s:6} before {med([m['before'] for m in v]):.2f} standing {sum(any(m['stands'][k] for k in BIG[s]) for m in v)/len(v):.2f} hit raw {med([m['hit_orig'] for m in v]):.2f} taken {med([m['hit_taken'] for m in v]):.2f} absorbed {med([m['hit_abs'] for m in v]):.2f} bellow 10s {med([m['bellow'] for m in v]):.2f} other {med([m['other'] for m in v]):.2f} lowest {med([m['low'] for m in v]):.2f} died {sum(m['died'] for m in v)} of {len(v)}")
print('\nraid cooldown at each bellow, pulls reaching it with at most one dead'); 
for n in sorted(R): print(' ', n, dict(C.Counter('+'.join(sorted({x[0] for x in b['raid']})) or '-' for P, b in R[n]).most_common()))
print('\nhealer mana at the end of the pull', [(round(P['dur']), P['res'], round(m, 2)) for P in load(sys.argv[1]) for a, s, m in P['power'] if s == 'Resto' and a == 'end'][:80])
