"""Before and after: the rows of 268_brewmaster.dsl with `tank_hit_ms` (AFTER) against the rows before it, on draws the choice (grid.py) did not use, and on the three logged
+24 Brewmasters at the three bosses. usage: PYTHONPATH=/tmp/i1903fd python3 final.py [DRAWS]"""
import multiprocessing as mp, statistics as st, sys
import replay as R, logs as L, check_model as C
from choose import heavy
from grid import PACKH, OWNP, LOGS
from plans import Plan
from norm import REFS
AFTER = dict(ci=True, lead=5.0, free=.4, horizon=25.0, pb=True, near=3.0, seen=1e-9)     # Celestial Infusion in the last 5 s before a heavy hit, else with both charges, under 40% health or none within 25 s; one Purifying Brew charge kept in the last 3 s
def cells(a):
    i, b, kw = a; lo, hi = C.windows(LOGS[i])[b]; x = [L.cell(LOGS[i], lo, hi, b, kw, k, s, .9) for k in (.85, .9, .95, 1.0, 1.05, 1.1) for s in (1.0, .85, .7)]
    return sum(bool(y.dead) for y in x), st.mean(max(0, y.low) for y in x)
if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200; jobs = []
    for pack in ({}, dict(pack=PACKH, **OWNP)):
        for key in (20, 22, 24):
            for s in (1.0, .85, .7):
                for name, kw in (("before", {}), ("after", AFTER)): jobs.append(((name + (", route pull 26 on the tank" if pack else ""), Plan(heavy(key), **kw), s, key), dict(draws=n, seed=4242, **pack)))
    R.table(jobs)
    print("logged +24 Brewmasters, 18 cells each (hits x0.85-1.1, healing x1.0, 0.85, 0.7): cells the tank dies in, mean lowest health; before -> after")
    J = [(i, b, kw) for b in C.BOSSES for i in range(3) for kw in ({}, AFTER)]
    with mp.get_context("fork").Pool() as p: out = p.map(cells, J)
    for k in range(0, len(J), 2): print(f"  {J[k][1]:12} {REFS[J[k][0]][1]:14} {out[k][0]:2}/18 {out[k][1]:4.0%} -> {out[k + 1][0]:2}/18 {out[k + 1][1]:4.0%}")
