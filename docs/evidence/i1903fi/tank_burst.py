"""tank_burst.py: the tank's worst fall within 5 s of each 20 s window (alive throughout, loss of 100k a second and more), gross and net of all healing, in seconds of the
window's mean loss; and how far loss and healing by creatures alive go together."""
import collections, pickle, statistics as st
import ours_need as O
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
tk, hl, role, al = O.reference()
G = [dict(taken=tk, heals=hl, role=role, deaths=[], o={"fight_s": 199}, key=("ref",))] + F
R = collections.defaultdict(list)
for f in G:
    tank = [m for m, r in f["role"].items() if r == "t"]
    if not tank: continue
    tank = tank[0]; n = int(f["o"]["fight_s"]); end = min([d[1] for d in f["deaths"]] or [n]); who = "ref" if f["key"][0] == "ref" else "ours"
    ev = sorted([(t[0], -t[4]) for t in f["taken"] if t[1] == tank and t[4]] + [(h[0], h[4]) for h in f["heals"] if h[2] == tank and h[4]])
    for a in range(0, int(end) - 20, 5 if who == "ref" else 10):
        w = [e for e in ev if a <= e[0] < a + 20]; loss = -sum(v for _, v in w if v < 0) / 20
        if loss < 1e5: continue
        gross = net = 0
        for i, (t0, v0) in enumerate(w):
            if v0 > 0: continue
            g = s = 0
            for t, v in w[i:]:
                if t >= t0 + 5: break
                s -= v; g -= min(v, 0); net = max(net, s); gross = max(gross, g)
        R[who, "100-200k" if loss < 2e5 else "200-350k" if loss < 3.5e5 else "350k+"].append((gross / loss, net / loss, net, loss))
for k, v in sorted(R.items()):
    d = lambda i, p: sorted(x[i] for x in v)[int(p * (len(v) - 1))]
    print(*k, len(v), "gross s of loss 50/75/90%", *(f"{d(0, p):.1f}" for p in (.5, .75, .9)), " net", *(f"{d(1, p):.1f}" for p in (.5, .75, .9)), " net k", *(f"{d(2, p) / 1e3:.0f}" for p in (.5, .75, .9)), f" loss {st.mean(x[3] for x in v) / 1e3:.0f}k")
