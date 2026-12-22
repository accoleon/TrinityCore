"""usage: uv run --with numpy python run.py kills.json [N] [SET ...]: the replay at the boss health curves of the five kills of +21 or more, three seeds of N a row, one process a row"""
import multiprocessing as mp, os, sys, time
import numpy as np
import replay as R
OLD_HEAL = None
def curves(path):
    import json
    for kill in sorted((k for k in json.load(open(path)) if k["level"] >= 21), key=lambda k: k["run"] != 26582959):
        first, cross = R.curve(kill); dur = kill["dur"] - first; ours = R.script("new", [c - first for c in cross], dur); b = sum(a == "bellow" and t + 10 <= dur for t, a in ours)
        yield kill, dur, ours, ((b - 4, b - 1), (b - 3,), (b - 2,)), b
LOW = [R.CLEAN[0][:4] + [190, 260], R.CLEAN[1][:4] + [190, 260]]; BASE = dict(bear="first", floor=.25, reflect=2, soak="tank")
SEEDS = (11, 12, 13)      # the rule was chosen on seeds 1 to 3
def one(job):
    name, i, dur, ours, last, n, walk, extra = job; P = R.fight_plan(ours, dur); D = []; S = []
    for s in SEEDS:
        D.append(R.replay("ours", ours, dur, n, seed=s, raid=last, need=extra.get("need", LOW), own=dict(plan=P, bear=1, release=.5, near=.25), walk=walk, one=extra.get("one", False), **BASE)[0]); S.append(R.replay.stats)
    a = np.concatenate(D); f = a.min(1); lost = np.isfinite(f); return name, i, 1000 * lost.mean(), [1000 * np.isfinite(x.min(1)).mean() for x in D], [1000 * ((f == a[:, m]) & lost).mean() for m in range(4)], S if S[0] else None
def best(job):
    """The fights lost under every one of the first 1, 2, 4 ... draws of the assignment, everything else in the fight the same."""
    i, dur, ours, last, n, walks = job; P = R.fight_plan(ours, dur); out = np.ones((len(walks), 3 * n), bool)
    for k, w in enumerate(walks): out[k] = np.concatenate([np.isfinite(R.replay("ours", ours, dur, n, seed=s, raid=last, need=LOW, own=dict(plan=P, bear=1, release=.5, near=.25), walk=w, **BASE)[0].min(1)) for s in SEEDS])
    return i, [1000 * out[:k].all(0).mean() for k in (1, 2, 4, 8, 16, 32) if k <= len(walks)]
def ceiling(walks, path, n):
    jobs = [(i, c[1], c[2], c[3], n, walks) for i, c in enumerate(curves(path))]
    with mp.Pool(5) as pool: out = pool.map(best, jobs, chunksize=1)
    print("lost under every one of the first 1, 2, 4, 8 ... assignments drawn"); [print(f"  curve {i}: " + " ".join(f"{x:4.0f}" for x in o)) for i, o in out]; print("  mean:    " + " ".join(f"{x:4.0f}" for x in np.mean([o for _, o in out], 0)), flush=True)
def table(sets, path, n, pick=None):
    C = [c for i, c in enumerate(curves(path)) if pick is None or i in pick]; jobs = [(name, i, c[1], c[2], c[3], n, walk, extra) for name, walk, extra in sets for i, c in enumerate(C)]
    with mp.Pool(min(28, len(jobs))) as pool: out = pool.map(one, jobs, chunksize=1)
    print("curves:", ", ".join(f"{c[0]['run']} +{c[0]['level']} {c[1]:.0f} s" for c in C))
    for name, *_ in sets:
        r = [o for o in out if o[0] == name]; print(f"{name:46} lost " + " ".join(f"{o[2]:4.0f}" for o in r) + f" mean {np.mean([o[2] for o in r]):4.0f}; first deaths Resto/Feral/Arms/Outlaw on the first curve " + "/".join(f"{x:.0f}" for x in r[0][4]))
        if r[0][5]:
            g = lambda k: np.mean([np.mean([s[k] for s in o[5]], 0) for o in r], 0); h = lambda x: "/".join(f"{y:.0f}" for y in np.atleast_1d(x))
            print(" " * 47 + f"touches {h(g('touch'))}, stack-ticks {h(g('tick'))} (last the tank), spikes {h(g('spike'))}, s off its place {h(g('away'))}, yards {h(g('walk'))}, bursts {float(g('burst')):.2f}, most stacks {h(g('top'))}", flush=True)
if __name__ == "__main__":
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 300; t = time.time()
    old = dict(rule="old", places="party", spikes="old"); room = lambda rule="sweep", spikes="round", **c: dict(places="room", rule=rule, spikes=spikes, cfg=dict(dict(cap=6, spare=1.5, patience=2), **c)); path = sys.argv[1]
    print("## before and after"); table([("no mushrooms and no spikes at all", None, dict(one=True)), ("BEFORE: old server, old rule", old, {}), ("logged server, old rule, straight walks", room("old", "straight"), {}), ("logged server, old rule, walks round", room("old"), {}),
        ("... as the references share them out", room("ref"), {}), ("... the tank's round, a longer cost for the others", room(plain=0, pow=2), {}), ("... the tank's round without holding circles", room(patience=0), {}), ("AFTER: logged server, new rule, walks round", room(), {}), ("... with straight walks", room(spikes="straight"), {})], path, n)
    print("\n## what is left: the after row without one source"); table([(f"without {k}", room(no=v), {}) for k, v in (("Toxic Spores", ("spore",)), ("Bonespikes", ("spike",)), ("Spoiled Supplies hits", ("supply",)), ("the bellows", ("bellow",)))], path, n)
    P = {"healer 10 yd, dealers 5 (as now)": None, "all at the boss": [[-3, 0]] * 4 + [[3, 0]], "healer 20 yd": [[-20, 0], [-4, -3], [-4, 3], [-5, 0], [3, 0]], "healer 30 yd": [[-30, 0], [-4, -3], [-4, 3], [-5, 0], [3, 0]], "round the boss at 5 yd": [[-5, 0], [0, 5], [0, -5], [-3.5, 3.5], [4, 0]]}
    print("\n## where the members stand, the after row"); table([(k, room(place=v), {}) for k, v in P.items()], path, n)
    print("\n## the best assignment in hindsight"); ceiling([room()] + [room(draw=i, jitter=.7, patience=[1, 2, 3, 4, 5][i % 5], cap=[4, 6, 8][i % 3]) for i in range(1, 32)], path, min(n, 300)); print(f"{time.time() - t:.0f} s")
