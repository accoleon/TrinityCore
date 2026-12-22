"""abil.py SPEC LO HI [KEY,KEY ...]: abilities of a spec in the seconds with LO-HI creatures alive and the member acting: k damage a second,
hits a minute, k a hit, crit share, casts a minute, hits a cast; the reference 26582959 (and the other refs' k/s) beside ours."""
import sys
from collections import defaultdict
import pack_lib as L
from specs import acts
SP = L.mpc.Spells()


def rows(sides, spec, lo, hi):
    ab = defaultdict(lambda: [0.0, 0, 0, 0]); secs = 0; cs = defaultdict(int)
    for s in sides:
        if spec not in s.dmg:
            continue
        n = L.alive_at(s); a = acts(s, spec); keep = {k for k, v in n.items() if lo <= v <= hi and k in a}; secs += len(keep)
        for t, sp, amt, tgt, crit, pet in s.dmg[spec]:
            if int(t) in keep:
                r = ab[name(sp, pet)]; r[0] += amt; r[1] += 1; r[2] += bool(crit)
        for t, sp in s.casts[spec]:
            if int(t) in keep:
                cs[name(sp, 0)] += 1
    return ab, cs, secs


def name(sp, pet):
    n = SP.name(sp) if sp else "Melee"
    return ("pet " if pet else "") + str(n)


if __name__ == "__main__":
    spec = next(x for x in L.SPECS if sys.argv[1].lower() in x.lower()); lo, hi = int(sys.argv[2]), int(sys.argv[3])
    keys = sys.argv[4].split(",") if len(sys.argv) > 4 else list(L.ARCH)
    o = rows([s for k in keys for s in L.ours(k)], spec, lo, hi)
    refs = [(sel, rows([L.ref(sel)], spec, lo, hi)) for sel in L.REFS if spec in L.ref(sel).dmg]
    r = refs[0][1]
    print(f"{spec}, {lo}-{hi} creatures alive; reference {r[2]} s, ours {o[2]} s ({','.join(keys)})")
    print(f"{'ability':30s} {'k/s ref':>8s} {'ours':>6s} | {'hits/min':>8s} {'ours':>6s} | {'k/hit':>6s} {'ours':>6s} | {'crit':>5s} {'ours':>5s} | {'casts/min':>9s} {'ours':>5s} | other refs k/s")
    for a in sorted(set(r[0]) | set(o[0]) | {c for c in list(r[1]) + list(o[1])}, key=lambda a: -max(r[0].get(a, [0])[0] / r[2], o[0].get(a, [0])[0] / o[2])):
        x, y = r[0].get(a, [0, 0, 0, 0]), o[0].get(a, [0, 0, 0, 0])
        if max(x[0] / r[2], y[0] / o[2]) < 2500 and max(r[1].get(a, 0) * 60 / r[2], o[1].get(a, 0) * 60 / o[2]) < .8:
            continue
        print(f"{a[:30]:30s} {x[0] / r[2] / 1e3:8.1f} {y[0] / o[2] / 1e3:6.1f} | {x[1] * 60 / r[2]:8.1f} {y[1] * 60 / o[2]:6.1f} | {x[0] / max(x[1], 1) / 1e3:6.1f} {y[0] / max(y[1], 1) / 1e3:6.1f} | {x[2] / max(x[1], 1):5.2f} {y[2] / max(y[1], 1):5.2f} | {r[1].get(a, 0) * 60 / r[2]:9.1f} {o[1].get(a, 0) * 60 / o[2]:5.1f} | "
              + " ".join(f"{q[0].get(a, [0])[0] / max(q[2], 1) / 1e3:.0f}" for _, q in refs[1:]))
    print(f"{'sum':30s} {sum(v[0] for v in r[0].values()) / r[2] / 1e3:8.1f} {sum(v[0] for v in o[0].values()) / o[2] / 1e3:6.1f}   casts/min {sum(r[1].values()) * 60 / r[2]:.1f} {sum(o[1].values()) * 60 / o[2]:.1f}")
