#!/usr/bin/env python3
"""Boss-only seconds split by the spec's damage cooldown: reference 26582959 (three bosses pooled) and our +24 Hoardmonger pulls.

  phase.py SPEC DB:RUN[,RUN] ... [--out]    SPEC = feral | arms | outlaw | brew;   --out: outside the cooldown, else inside

Inside = the 20 s after Incarnation 102543 / Avatar 107574 / Adrenaline Rush 13750 / Invoke Niuzao 132578. Columns: casts a
minute, hits a minute, the mean non-critical hit (k), crit share, k/s.
"""
import collections, sys
import boss
CD = {"feral": ("Druid-Feral", 102543), "arms": ("Warrior-Arms", 107574), "outlaw": ("Rogue-Outlaw", 13750), "brew": ("Monk-Brewmaster", 132578)}
NM = {"hoard": "The Hoardmonger", "sentinel": "Sentinel of Winter", "nalorakk": "Nalorakk"}


def side(rows, out):
    """rows: [(T, dmg, cast, solo(sec)->bool)]"""
    A = collections.defaultdict(lambda: [0, 0, 0, 0, 0.0]); secs = 0
    for T, d, c, solo, cdid in rows:
        cds = [t for t, s in c if s == cdid]
        ins = lambda t: any(x <= t < x + 20 for x in cds)
        keep = lambda t: solo(t) and (ins(t) != out)
        secs += sum(1 for i in range(int(T)) if keep(i + .5))
        for y in d:
            if keep(int(y[0]) + .5):
                a = A[boss.SP.name(y[1])]; a[0] += y[2]; a[1] += 1; a[2] += bool(y[4])
                if not y[4]: a[4] += y[2]
        for t, s in c:
            if keep(int(t) + .5): A[boss.SP.name(s)][3] += 1
    return A, secs


def main():
    out = "--out" in sys.argv; av = [a for a in sys.argv[1:] if a != "--out"]
    spec, cdid = CD[av[0]]
    boss.SP = boss.mc.Spells(db2=True)
    R = []
    for b, nm in NM.items():
        ref, T, pl, ab = boss.load_ref("26582959", b); boss.SP.names.update(ab)
        bad = {int(d[0] // 2) for x in pl.values() for d in x["dmg"] if d[5] != nm}
        R.append((T, pl[spec]["dmg"], pl[spec]["cast"], lambda t, bad=bad: int(t // 2) not in bad, cdid))
    O = [(x[1], x[2], x[3], (lambda t, bad={int(d[0] // 2) for d in x[2] if d[5] != "The Hoardmonger"}: int(t // 2) not in bad and t > 2), cdid)
         for x in boss.ours("hoard", 24, av[1:]) if x[0] == spec]
    (r, rs), (o, os_) = side(R, out), side(O, out)
    f = lambda a, s: (a[3] / s * 60, a[1] / s * 60, a[4] / max(1, a[1] - a[2]) / 1e3, 100 * a[2] / max(1, a[1]), a[0] / s / 1e3)
    tot = lambda A, s: sum(a[0] for a in A.values()) / max(1, s) / 1e3
    print(f"## {spec} {'outside' if out else 'inside'} {boss.SP.name(cdid)}: reference {tot(r, rs):.0f}k/s ({rs} s), ours {tot(o, os_):.0f}k/s ({os_} s)")
    print(f"{'ability':30s} | cast/m hit/m noncrit crit   k/s | cast/m hit/m noncrit crit   k/s |  lost  noncrit ratio")
    z = [0, 0, 0, 0, 0.0]
    for k in sorted(set(r) | set(o), key=lambda k: -(f(r.get(k, z), max(1, rs))[4] - f(o.get(k, z), max(1, os_))[4])):
        a, b = f(r.get(k, z), max(1, rs)), f(o.get(k, z), max(1, os_))
        if max(a[4], b[4]) < 0.7 and max(a[0], b[0]) < 0.5: continue
        fm = lambda v: f"{v[0]:6.1f} {v[1]:5.1f} {v[2]:7.1f} {v[3]:4.0f} {v[4]:5.1f}"
        print(f"{k[:30]:30s} | {fm(a)} | {fm(b)} | {a[4] - b[4]:5.1f}  " + (f"{b[2] / a[2]:.2f}" if a[2] and b[2] else ""))


if __name__ == "__main__":
    main()
