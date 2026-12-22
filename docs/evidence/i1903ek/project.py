#!/usr/bin/env python3
"""Arithmetic projection of the boss kill times. Nothing here is measured on the fixed build.

Per spec: our damage to The Hoardmonger alone per second alive (one-hoard-dj89.txt) over the reference's in the same seconds. That ratio is
applied to the reference's damage per second at each boss (whole kill, trash included), and the kill time is the reference's divided by the
party's ratio. So it assumes nobody dies, the same trash pulled in, and that the Hoardmonger ratio holds at the other two bosses.
"""
T = {"The Hoardmonger": 237, "Sentinel of Winter": 224, "Nalorakk": 223}
REF = {"Brewmaster": (188, 218, 171), "Feral": (448, 499, 365), "Arms": (441, 471, 403), "Outlaw": (416, 462, 348), "Restoration": (49, 58, 59)}
OURS = {"Brewmaster": (149, 95), "Feral": (206, 218), "Arms": (224, 241), "Outlaw": (210, 229), "Restoration": (21, 32)}
C = 2.25  # critical strike against a normal hit
f = lambda n, d, crit, sec: n * d * (1 + (C - 1) * crit) / sec  # hits, k per normal hit, critical share, seconds alive -> k/s
FE, BM = 838 + 1151, 3496  # runs 4, 6, 8, 9, as perhit-before.txt
AR = 441 + 418  # runs 8, 9, as rolling.txt
# hits, k per normal hit and critical share: Feral and Brewmaster from perhit-before.txt, Arms from rolling.txt
CH = {
    "Feral": {"Unseen Slash carried once": -f(770, 48.0 - 27.8, .42, FE) - f(711, 26.7 - 21.4, .42, FE),
              "Frantic Frenzy fractional remainder (upper bound: to the reference's tick)": f(499, 35.1 - 26.5, .35, FE) + f(272, 24.4 - 15.9, .40, FE),
              "Rake from stealth in Incarnation (estimate)": 3.5},
    "Arms": {"Deep Wounds fractional remainder and Bladestorm applications (rolling.txt: 1.77 -> 2.63, ticks 930 -> 997)":
             f(887, 4.97, .45, AR) * (2.63 / 1.77 * 997 / 930 - 1),
             "item procs and Perfected Guillotine during Bladestorm (estimate)": 3.5},
    "Brewmaster": {"Empty Barrel from Brews only (10.7 -> 3.5 a minute)": -f(832, 46.4, .38, BM) * (1 - 3.5 / 10.7),
                   "Keg Smash resets that go with it (14.9 -> 10.1 a minute, no filler counted)": -f(1175, 33.2, .35, BM) * (1 - 10.1 / 14.9),
                   "Invoke Niuzao (estimate)": 2.0},
}


def kill(rate):
    out = []
    for i, (b, t) in enumerate(T.items()):
        ref = sum(v[i] for v in REF.values())
        our = sum(v[i] * rate[s] / OURS[s][1] for s, v in REF.items())
        out.append((b, t, t * ref / our))
    return out


before = {s: o for s, (o, _) in OURS.items()}
for s, d in CH.items():
    for k, v in d.items(): print(f"{s:11s} {v:+6.1f}k/s  {k}")
after = {s: before[s] + sum(CH.get(s, {}).values()) for s in before}
upper = dict(after, Outlaw=OURS["Outlaw"][1])
for n, r in (("before", before), ("after", after), ("after, Outlaw at the reference's rate (i1903dr's changes, unmeasured)", upper)):
    k = kill(r); tot = sum(x[2] for x in k)
    print(f"\n{n}: " + ", ".join(f"{s} {v:.0f}" for s, v in r.items()) + f"; party {sum(r.values()):.0f}k/s")
    for b, t, x in k: print(f"  {b:20s} reference {t} s ({t/19.21:.1f}% of 1921 s)  projected {x:.0f} s ({x/19.21:.1f}%)")
    print(f"  {'all three':20s} reference {sum(T.values())} s ({sum(T.values())/19.21:.1f}%)  projected {tot:.0f} s ({tot/19.21:.1f}%)")
