"""gain.py: the damage dealers' own damage a second in the 20 s after a major cooldown over that with it down, by creatures alive (3 s windows after
the draw): whether a cooldown gives a larger factor on more creatures."""
from collections import defaultdict
import pack_lib as L
from abil import name
from curvefit import CD
for tag, sides in (("ours", [s for k in L.ARCH for s in L.ours(k)]), ("refs", [L.ref(r) for r in L.REFS])):
    for sp, cds in CD.items():
        a = defaultdict(lambda: [0, 0, 0, 0])
        for s in sides:
            if sp not in s.dmg: continue
            al = L.alive_at(s); d = defaultdict(float); ts = [t for t, q in s.casts.get(sp, ()) if name(q, 0) in cds]
            for x in s.dmg[sp]: d[int(x[0])] += x[2] / 1e3
            for k, n in al.items():
                b = 1 if n <= 1 else 2 if n == 2 else 3 if n <= 4 else 5 if n <= 6 else 7 if n <= 9 else 10
                on = any(0 <= k - t < 20 for t in ts); a[b][2 * on] += d.get(k, 0); a[b][2 * on + 1] += 1
        print(f"{tag} {sp:14s} " + "  ".join(f"{b}+: {a[b][0] / max(1, a[b][1]):4.0f} -> {a[b][2] / max(1, a[b][3]):4.0f} x{(a[b][2] / max(1, a[b][3])) / max(1, a[b][0] / max(1, a[b][1])):.2f} ({a[b][3]} s)" for b in sorted(a)))
