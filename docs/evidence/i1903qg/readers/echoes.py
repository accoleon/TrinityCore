"""echoes.py S.pkl: bursts of Subtlety's Nimble Flurry 459497 (hits within 0.05 s) and of Goremaw's Bite (Echo) 1309309: bursts a minute of seconds with five or more alive, targets and k per burst, and the other damage of the rogue in the
0.15 s before each Flurry burst by spell with Flurry's sum over that damage."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); NM = S["26968381"].s["names"]
for k, x in S.items():
    ok = {i for i in x.trash if len(x.alive[i]) >= 5}; d = sorted(h for h in x.s["d"] if h[1] == "Subtlety")
    for q in (459497, 1309309):
        B = []
        for h in d:
            if h[2] == q and int(h[0]) in ok:
                if B and h[0] - B[-1][0] < .05: B[-1][1].append(h)
                else: B.append([h[0], [h]])
        if not B: continue
        print(k, x.s["lv"], q, f"{60 * len(B) / len(ok):.1f} bursts a min, targets {st.mean(len({h[5] for h in b}) for _, b in B):.1f}, hits {st.mean(len(b) for _, b in B):.1f}, k a burst {st.mean(sum(h[3] for h in b) for _, b in B) / 1e3:.0f}, k/s {sum(h[3] for _, b in B for h in b) / len(ok) / 1e3:.0f}", end="; ")
        if q == 459497:
            src = C.Counter(); amt = C.defaultdict(list); j = 0
            for t, b in B:
                while j < len(d) and d[j][0] < t - .15: j += 1
                near = C.Counter(); i = j
                while i < len(d) and d[i][0] <= t + .02:
                    if d[i][2] not in (459497, 279043, 386081, 0, 315585, 1309309) and d[i][3] > 60000 / 10: near[d[i][2]] += d[i][3]
                    i += 1
                if near: m = near.most_common(1)[0]; src[m[0]] += 1; amt[m[0]].append((sum(h[3] for h in b) / len(b) / m[1], m[1]))
                else: src["none"] += 1
            print(", ".join(f"{NM.get(a, a)}[{a}] {60 * n / len(ok):.1f}/min {st.median(v[0] for v in amt[a]) if a in amt else 0:.3f}" for a, n in src.most_common(9)))
        else: print()
