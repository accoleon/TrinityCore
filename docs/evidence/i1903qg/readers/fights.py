"""fights.py S.pkl [KEYS]: every trash fight of a key (gaps up to 5 s closed): start, length, creatures in all, most alive, seconds with one and with two or three alive, party k/s, the entries (count) and the last creature's time alone."""
import sys, collections as C; import lib
S = lib.load(sys.argv[1]); K = sys.argv[2].split(",") if len(sys.argv) > 2 else list(S)
for k in K:
    x = S[k]; print(k, x.s["lv"], "boss windows", [(round(a), round(b)) for a, b in x.boss])
    for a, b in lib.spans(x.trash, 5):
        n = C.Counter(len(x.alive[i]) for i in range(a, b + 1)); g = set().union(*(x.alive[i] for i in range(a, b + 1))); d = sum(x.dmg[s][i] for s in lib.SPECS for i in range(a, b + 1)); E = C.Counter(x.ent[z] for z in g)
        last = next((i for i in range(b, a - 1, -1) if len(x.alive[i]) > 1), a); tail = C.Counter(x.ent[z] for i in range(last + 1, b + 1) for z in x.alive[i])
        dead = sum(1 for s, u, v in x.s["dead"] if u < b and v > a)
        print(f"  {a}-{b} {b - a + 1} s | {len(g)} in all, most {max(n)} | 1: {n[1]} s, 2-3: {n[2] + n[3]} s | {d / (b - a + 1) / 1e3:.0f} k/s | {dict(E.most_common(7))} | last alone {b - last} s {dict(tail)}" + (f" | {dead} dead" if dead else ""))
