"""perhit.py SPEC: k a non-critical hit per ability on creatures alive, matched by the state of the member's burst: `in` = within the major
cooldown's buff window after its cast (Avatar 20 s, Incarnation 20 s, Adrenaline Rush 20 s, none for others), `out` = outside; strikes on 3+ creatures and on fewer apart. Columns: refs, then ours per run."""
import statistics as st, sys
from collections import defaultdict
import pack_lib as L
from abil import name
CD = {"Warrior-Arms": ("Avatar", 20), "Druid-Feral": ("Incarnation: Avatar of Ashamane", 20), "Rogue-Outlaw": ("Adrenaline Rush", 20),
      "Monk-Brewmaster": ("Invoke Niuzao, the Black Ox", 25), "Shaman-Restoration": ("Ascendance", 15)}


def med(sides, spec):
    out = defaultdict(list); cd, dur = CD[spec]
    for s in sides:
        if spec not in s.dmg:
            continue
        w = [t for t, sp in s.casts[spec] if name(sp, 0) == cd]
        for x in s.dmg[spec]:
            if not x[4]:
                out[(name(x[1], x[5]), any(t <= x[0] <= t + dur for t in w))].append(x[2])
    return out


if __name__ == "__main__":
    spec = next(x for x in L.SPECS if sys.argv[1].lower() in x.lower())
    cols = [(k, med([L.ref(k)], spec)) for k in L.REFS if spec in L.ref(k).dmg] + [(k, med(L.ours(k), spec)) for k in ("dd5", "df3", "dg2", "dg6", "dj")]
    print(f"{spec}: mean k a non-critical hit outside / inside the major cooldown\n{'':26s}" + " ".join(f"{k[:8]:>13s}" for k, _ in cols))
    keys = {a for a, _ in cols[-1][1]}
    for a in sorted(keys, key=lambda a: -sum(cols[-1][1].get((a, i), [0]) and sum(cols[-1][1].get((a, i), [0])) for i in (0, 1)))[:26]:
        print(f"{a[:25]:26s}" + " ".join(f"{(f'{st.mean(c[(a, False)]) / 1e3:.1f}' if len(c.get((a, False), [])) >= 5 else '-'):>6s}/{(f'{st.mean(c[(a, True)]) / 1e3:.1f}' if len(c.get((a, True), [])) >= 5 else '-'):6s}" for _, c in cols))
