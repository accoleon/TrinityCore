#!/usr/bin/env python3
"""The size of a hit on the boss above 35% health: mean non-critical hit (k), crit share and hits, reference (three bosses) against
our Hoardmonger pulls, inside and outside the spec's cooldown (phase.py CD).

  perhit.py SPEC DB:RUN[,RUN] ...
"""
import collections, sys
import boss, phase


def add(A, rows, cast, cdid, end, nm):
    cds = [t for t, s in cast if s == cdid]
    for y in rows:
        if y[5] == nm and y[0] < end:
            a = A[(any(x <= y[0] < x + 20 for x in cds), boss.SP.name(y[1]))]
            a[0] += 1; a[1] += bool(y[4])
            if not y[4]: a[2].append(y[2])


def main():
    spec, cdid = phase.CD[sys.argv[1]]
    boss.SP = boss.mc.Spells(db2=True)
    new = lambda: collections.defaultdict(lambda: [0, 0, []])
    R, O = new(), new()
    for b, nm in phase.NM.items():
        ref, T, pl, ab = boss.load_ref("26582959", b); boss.SP.names.update(ab)
        hits = sorted((d[0], d[2]) for x in pl.values() for d in x["dmg"] if d[5] == nm)
        tot, run, end = sum(h[1] for h in hits), 0, T
        for t, a in hits:
            run += a
            if run > .65 * tot: end = t; break
        print(f"{b}: boss at 35% after {end:.0f} s of {T:.0f}")
        add(R, pl[spec]["dmg"], pl[spec]["cast"], cdid, end, nm)
    for x in boss.ours("hoard", 24, sys.argv[2:]):
        if x[0] == spec: add(O, x[2], x[3], cdid, 1e9, "The Hoardmonger")
    m = lambda v: sum(v) / len(v) / 1e3 if v else 0
    print(f"{spec}\n{'ability':28s} {'cd':>3s} | {'ref hits':>8s} {'noncrit':>7s} crit | {'ours':>6s} {'noncrit':>7s} crit | ratio")
    for k in sorted(set(R) & set(O), key=lambda k: (k[1], not k[0])):
        r, o = R[k], O[k]
        if len(r[2]) < 4 or len(o[2]) < 4: continue
        print(f"{k[1][:28]:28s} {'in' if k[0] else 'out':>3s} | {r[0]:8d} {m(r[2]):7.1f} {100*r[1]/r[0]:4.0f} | {o[0]:6d} {m(o[2]):7.1f} {100*o[1]/o[0]:4.0f} | {m(o[2])/m(r[2]):.2f}")


if __name__ == "__main__":
    main()
