"""blastbuffs.py S.pkl: the Elemental's three Elemental Blast buffs (10 s, a refresh keeps up to 3 s) replayed over its recorded blasts (a buff 0.5 s before each blast hit, a missing one first): share of the combat seconds each is up on
average, with the buffs of its own casts and overloads, and with the Ancestors' blasts (465717) too; Elemental damage a key."""
import sys, random, collections as C; import lib
S = lib.load(sys.argv[1])
def up(ts, comb):
    random.seed(1); e = [0, 0, 0]; at = C.Counter(); i = 0
    for s in comb:
        while i < len(ts) and ts[i] <= s:
            t = ts[i]; m = [k for k in range(3) if e[k] <= t] or [0, 1, 2]; k = random.choice(m); e[k] = t + 10 + min(3, max(0, e[k] - t)); i += 1
        at.update(k for k in range(3) if e[k] > s)
    return sum(at.values()) / 3 / len(comb)
for g, ss in lib.groups(S).items():
    a = b = n = m = 0; dm = 0; c = 0
    for x in ss:
        h = [(d[0] - .5, d[2]) for d in x.s["d"] if d[1] == "Elemental" and d[2] in (117014, 120588, 465717)]; comb = [i for i in range(x.n) if x.fight[i]]
        a += len(comb) * up(sorted(t for t, q in h if q != 465717), comb); b += len(comb) * up(sorted(t for t, q in h), comb); c += len(comb); n += sum(q != 465717 for _, q in h); m += sum(q == 465717 for _, q in h); dm += sum(d[3] for d in x.s["d"] if d[1] == "Elemental")
    print(f"{g:8} own blasts and overloads {n / len(ss):.0f} a key, Ancestors' {m / len(ss):.0f}; a buff is up {100 * a / c:.0f}% of the combat without the Ancestors', {100 * b / c:.0f}% with; Elemental damage {dm / len(ss) / 1e6:.0f} M a key")
