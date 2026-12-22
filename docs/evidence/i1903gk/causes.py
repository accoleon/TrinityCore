#!/usr/bin/env python3
"""causes.py: one line per stand's first death (all others alive, nobody dead in the 30 s before)."""
import lib, collections
nm = lambda p: lib.SP.get(p["spell"], str(p["spell"])) if p["spell"] else "melee"
def stands(P):
    o = []; last = -99
    for d in P.deaths:
        if d[0] >= P.hoard: break
        if d in P.firsts() and d[0] - last > 30: o.append(d)
        last = d[0]
    return o
if __name__ == "__main__":
    print("t s = seconds of the key; fall = seconds from the last moment at 80% health or more; share = damage of the fall in maximum health (absorbed not counted); own/group = ready and unused; cr = creatures alive")
    for s in lib.PARTIES:
        P = lib.Party(s); al = [d for d in P.deaths if d[0] < P.hoard]
        W = [t for t, g, k, _, _, p in P.ev if k == "wipe/wipe" and p.get("result") == "detected"]
        for t, g, p, x, y in stands(P):
            r = P.role[g]; h = [a for a, f, *_ in P.hp[g] if f >= .8 and a < t]; f0 = max(h) if h else t - 20; mx = max(q["max_hp"] for a, q, *_ in P.taken[g] if a > t - 5)
            c = collections.Counter(); k = collections.Counter(); ab = 0
            for a, q, *_ in P.taken[g]:
                if f0 - .02 <= a <= t + .03 and (q["damage"] or q["absorbed"]): c[nm(q)] += q["damage"] / mx; k[nm(q)] += 1; ab += q["absorbed"] / mx
            rd = [v[0] for sp, v in lib.OWN[r].items() if (u := P.used(g, sp, t)) is None or t - u >= v[1]]; pt = [a for a, z in P.pots[g] if z == lib.POT]
            stood = [v[0] for sp, v in lib.OWN[r].items() if (u := P.used(g, sp, t)) and t - u <= v[2]]
            gr = [v[0] for sp, v in lib.GROUP.items() if P.alive(P.gid[v[2]], t) and ((u := P.used(P.gid[v[2]], sp, t)) is None or t - u >= v[1])]
            M = P.mobs(t); e = collections.Counter(q[4] for _, q in M); after = sum(1 for d in al if 0 < d[0] - t < 60); wp = any(0 <= w - t < 60 for w in W)
            print(f"{s} {t:6.1f} {r:6s} fall {t-f0:4.1f}s " + ", ".join(f"{a} x{k[a]} {v:.0%}" for a, v in c.most_common(4)) + f" (absorbed {ab:.0%}) | stood: {', '.join(stood) or '-'} | ready: {', '.join(rd + (['potion'] if not pt else []))} | group: {', '.join(gr) or '-'} | cr {len(M)}: " + ", ".join(f"{v} {a.split()[-1]}" for a, v in e.most_common(5)) + f" | {after} more dead in 60 s{', WIPE' if wp else ''}")
