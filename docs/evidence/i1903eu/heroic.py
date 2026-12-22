"""heroic.py: the Arms Warrior's Slam 1464 and Heroic Strike 1269383 casts a minute by creatures alive, and Heroic Strike's hits by spell."""
from collections import Counter
import pack_lib as L
from abil import name
def row(tag, sides):
    sec = Counter(); c = Counter()
    for s in sides:
        al = L.alive_at(s)
        b = lambda t: "1-2" if al.get(int(t), 0) <= 2 else "3-6" if al[int(t)] <= 6 else "7+"
        for t in al: sec[b(t)] += 1
        for t, sp in s.casts.get("Warrior-Arms", ()):
            n = name(sp, 0) if isinstance(sp, int) else sp
            if n in ("Slam", "Heroic Strike", "Cleave", "Mortal Strike", "Overpower", "Execute"): c[(b(t), n)] += 1
    print(f"{tag:10}", {k: {n: round(60 * c[(k, n)] / max(1, sec[k]), 1) for n in ("Slam", "Heroic Strike", "Cleave", "Mortal Strike", "Overpower", "Execute")} for k in ("1-2", "3-6", "7+")}, dict(sec))
for r in L.REFS: row(r, [L.ref(r)])
for k in ("dd5", "df3", "dg6", "dj"): row(k, L.ours(k))
print("Cleave casts followed within 0.6 s by Fervor of Battle's strike: by a Heroic Strike, by a Slam (casts, not hits)")
tot = [0, 0]
for tag, sides in [(r, [L.ref(r)]) for r in L.REFS] + [("ours", [s for k in L.ARCH for s in L.ours(k)])]:
    a = [0, 0]
    for s in sides:
        h = [(x[0], name(x[1], x[5])) for x in s.dmg.get("Warrior-Arms", ()) if x[1]]
        hs = sorted(t for t, n in h if n == "Heroic Strike"); sl = sorted(t for t, n in h if n == "Slam")
        own = [t for t, q in s.casts.get("Warrior-Arms", ()) if name(q, 0) in ("Slam", "Heroic Strike")]
        for t, q in s.casts.get("Warrior-Arms", ()):
            if name(q, 0) == "Cleave" and not any(-.7 <= t - o <= .7 for o in own):
                if any(-.05 <= u - t <= .6 for u in hs): a[0] += 1
                elif any(-.05 <= u - t <= .6 for u in sl): a[1] += 1
    print(f"  {tag}: {a[0]} Heroic Strike, {a[1]} Slam")
    if tag != "ours": tot = [x + y for x, y in zip(tot, a)]
print("  references together:", tot)
