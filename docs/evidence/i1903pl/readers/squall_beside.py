"""squall_beside.py: the recorded gathers in which the party struck The Winter Squall 250478 with other creatures: this tree's chance, the healing the projection gives the members (`party_heal`), and what the seconds with it and two or more others really held: loss and healing on the members beside the tank, their least health, deaths."""
import facts as X
R = X.R; F = [f for f in R.load('no', 'nb', 'mj') if R.judged(f)]; R.health(F); L = X.lib('tree')
print('set level party | at s | creatures | chance (tank, others) | seconds beside two or more | others lost, healed a second (k) | party_heal (k) | highest 5 s healing on the others (k) | deaths')
for f in F:
    s = [l for l in f['life'].values() if l[2] == R.SQUALL and l[3]]
    if not s: continue
    x, o = X.project(L, f); a, b = s[0][:2]; O = [v for m, v in f['by'].items() if m[0] != 't']; n = int(f['o']['fight_s'])
    T = [i for i in range(max(0, int(a)), min(n, int(b) + 1)) if sum(l[0] <= i < l[1] and l[2] != R.SQUALL and l[2] in R.SEED for l in f['life'].values()) >= 2]
    if len(T) < 5: continue
    got = lambda j, I: sum(v[j][i] for v in O for i in I) / len(I) / 1e3
    print(f"{f['src']} +{f['level']} {f['group'][-1]} | {f['at']:5.0f} | {R.size(f):2}+1 | {x:.2f} ({o[0]:.2f}, {o[1]:.2f}) | {len(T):3} | {got(0, T):.0f}, {got(1, T):.0f} | {f['d']['party_heal'] / 1e3:.0f} | {max(got(1, range(i, i + 5)) for i in T if i + 5 <= n) if any(i + 5 <= n for i in T) else 0:.0f} | {len(f['deaths'])}")
