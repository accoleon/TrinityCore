import sys
import replay as R
from plans import *
HEAVY = [(t, R.SLAM / 1465e3, True) for t in R.SLAMS]
def heavy(key): return [(t, z * 1.1 ** (key - 24), a) for t, z, a in HEAVY]
if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 100; PACKH = R.pack_hits(); REFOWN = dict(own=[190e3, 236e3, 297e3, 297e3, 339e3, 504e3], others=[75e3, 75e3, 111e3, 111e3, 128e3, 127e3])
    jobs = []
    for name, kw in CANDS:
        for s, k, x in ((.7, 24, {}), (.85, 26, {}), (.7, 26, {}), (1.0, 24, dict(pack=PACKH, **REFOWN)), (.85, 24, dict(pack=PACKH, **REFOWN)), (.85, 22, dict(pack=PACKH, **REFOWN))):
            jobs.append(((name + (", pack" if x else ""), Plan(heavy(k), **kw), s, k), dict(draws=n, **x)))
    R.table(jobs)
