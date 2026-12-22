"""gap_phase.py DB RUNS: the seconds lost in gaps of over 2 s without a rotation cast, by the second of the boss's 40.1 s cycle (0 = the bellow hits) in 4 s steps,
ours / reference seconds a cycle; with a spec and LO HI the gaps that begin there, one line each with what the member logged."""
import collections, json, math, sys
from dps_compare import *
from gaps import OFF
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); sp = mpc.Spells()
FIRST, CYC = 8.0, 40.1
def ph(t): return (t - FIRST) % CYC
if len(sys.argv) < 4:
    for s in ("Brewmaster", "Arms", "Outlaw", "Feral"):
        H = {"o": [0] * 11, "r": [0] * 11}; T = {"o": 0, "r": RL}
        def add(k, ts):
            for p, q in zip(ts, ts[1:]):
                if q - p > 2:
                    x = p + 1.5
                    while x < q: H[k][int(ph(x) // 4)] += .1; x += .1
        add("r", [t for t, i in R[s][1] if sp.name(i) not in OFF])
        for k, t, m, o, run in pulls:
            g = next(x for x, y in m.items() if y == s); t = min(t, RL); T["o"] += t; add("o", [x for x, i in events(c, run, g, o, o + t * 1e3)[1] if sp.name(i) not in OFF])
        print(f"{s:11}", " ".join(f"+{i * 4}:{H['o'][i] / T['o'] * CYC:.1f}/{H['r'][i] / T['r'] * CYC:.1f}" for i in range(10)))
else:
    s, lo, hi = sys.argv[3], float(sys.argv[4]), float(sys.argv[5]); nmax = int(sys.argv[6])
    out = []
    for k, t, m, o, run in pulls:
        g = next(x for x, y in m.items() if y == s); ts = [x for x, i in events(c, run, g, o, o + t * 1e3)[1] if sp.name(i) not in OFF]
        ev = [((x - o) / 1e3, ty, X, Y, json.loads(p)) for x, ty, X, Y, p in c.execute("select t,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? and type not in('done','aura','projection','deadly','planned','white','entry','release','claim','cast','pet_white','accepted','stagger_cleared') order by t,id", (run, g, o, o + t * 1e3))]
        for p, q in zip(ts, ts[1:]):
            if q - p > 2.5 and lo <= ph(p) <= hi:
                w = [e for e in ev if p < e[0] < q]; pos = [e for e in w if e[2]]
                f = lambda d: next((f"{d[x]:.1f}" for x in ("distance", "dist", "gap") if isinstance(d.get(x), (int, float))), "")
                out.append((q - p, f"{k} {p:.0f}s bellow+{ph(p):.0f} for {q - p:.1f} moved {math.dist(pos[0][2:4], pos[-1][2:4]) if len(pos) > 1 else 0:.0f}: " + " ".join(f"{x - p:.1f}{ty}:{str(d.get('what') or d.get('why') or d.get('reason') or d.get('state') or d.get('kind') or '')[:22]}{':' + sp.name(d['spell'])[:14] if d.get('spell') else ''}{f(d)}" for x, ty, X, Y, d in w)))
    out.sort(reverse=True); print(len(out), "gaps,", round(sum(x[0] - 1.5 for x in out)), "s"); print("\n".join(x[1][:560] for x in out[:nmax]))
