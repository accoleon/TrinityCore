"""The hold of Celestial Infusion: how long before the heavy hit it may go up, at what health it is spent anyway, how far ahead a heavy hit holds it. Chosen on the first
columns, the last two held out. usage: PYTHONPATH=/tmp/i1903fd python3 grid.py"""
import itertools, multiprocessing as mp, statistics as st
import replay as R, logs as L, check_model as C
from choose import heavy
from plans import Plan
from norm import ref, REFS
PACKH = R.pack_hits(); OWNP = dict(own=[190e3, 236e3, 297e3, 297e3, 339e3, 504e3], others=[75e3, 75e3, 111e3, 111e3, 128e3, 127e3]); LOGS = [ref(c) for c, _ in REFS]
def syn(kw, key, s, seed, n, x): r = R.row("", Plan(heavy(key), **kw), s, key, draws=n, seed=seed, **x); return f"{r['tank']:4.0%} {r['low'][0]:4.0%}"
def log(kw, i, b="Nalorakk"):
    r = LOGS[i]; lo, hi = C.windows(r)[b]; x = [L.cell(r, lo, hi, b, kw, k, s, .9) for k in (.85, .9, .95, 1.0, 1.05, 1.1) for s in (1.0, .9, .8, .7)]; return f"{sum(bool(y.dead) for y in x):2}/24 {st.mean(max(0, y.low) for y in x):3.0%}"
def one(kw):
    p = dict(pack=PACKH, **OWNP)
    return kw, [syn(kw, 25, 1.0, 1, 60, p), syn(kw, 24, .85, 1, 60, p), syn(kw, 26, .7, 1, 60, {}), syn(kw, 24, .7, 1, 60, {}), log(kw, 0), "| held out", syn(kw, 25, 1.0, 77, 60, p), syn(kw, 24, .85, 77, 60, p), syn(kw, 26, .7, 77, 60, {}), log(kw, 1), log(kw, 2)]
if __name__ == "__main__":
    G = [{}] + [dict(ci=True, lead=a, free=f, horizon=h) for a in (3.0, 6.0, 9.0) for f in (.4, .6) for h in (12.0, 25.0, 1e8)] + [dict(ci=True, lead=a, free=.4, horizon=25.0) for a in (4.0, 5.0)] + [dict(ci=True, lead=a, free=.4, horizon=25.0, pb=True, near=n) for a in (4.0, 5.0, 6.0) for n in (3.0, 6.0)]
    B = dict(ci=True, lead=5.0, free=.4, horizon=25.0, pb=True, near=3.0, seen=1.0)
    G += [B, dict(B, seen=None, fb='last', recover=360.0), dict(B, fb='last', recover=360.0), dict(B, fb='last', recover=197.0), dict(B, fb='low'), dict(B, fb='real', floor=.15), dict(ci=True, lead=5.0, free=.4, horizon=25.0, seen=1.0), dict(B, seen=1e-9)]
    print("tank deaths and median lowest: pack +25 x1, pack +24 x0.85, no pack +26 x0.7, no pack +24 x0.7, first log | pack +25 x1, pack +24 x0.85, no pack +26 x0.7, second and third log")
    with mp.get_context("fork").Pool() as p:
        for kw, v in p.imap(one, G): print(f"{str({k: x for k, x in kw.items() if k != 'ci'} or 'before'):52}", "  ".join(v), flush=True)
