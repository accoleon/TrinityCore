"""hitsize.py S.pkl SPEC MIN MAX: hits on trash with MIN to MAX creatures alive, per spell id: hits a minute of those seconds, low decile and median of a hit that did not crit, crit share, k/s."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); sp, lo, hi = sys.argv[2], int(sys.argv[3]), int(sys.argv[4]); NM = S["26968381"].s["names"]; G = {"+24": [S["26968381"]], "+21": [S["22980036"]], "po": [S[k] for k in S if k[:2] == "po"], "no": [S[k] for k in S if k[:2] == "no"]}; T = {}; sec = {}
for g, ss in G.items():
    T[g] = C.defaultdict(list); sec[g] = 0
    for x in ss:
        ok = {i for i in x.trash if lo <= len(x.alive[i]) <= hi}; sec[g] += len(ok)
        for d in x.s["d"]:
            if d[1] == sp and int(d[0]) in ok and d[3] > 0 and not d[7]: T[g][d[2]].append((d[3], d[4]))
print(sp, f"{lo}-{hi} alive, seconds", sec, "| per side: k/s, hits a min, p10/median non-crit in k, crit %")
tot = C.Counter()
for g in T:
    for q, v in T[g].items(): tot[q] = max(tot[q], sum(a for a, _ in v) / sec[g])
for q, _ in tot.most_common(26):
    o = []
    for g in G:
        v = T[g].get(q, []); n = sorted(a for a, c in v if not c)
        o.append(f"{sum(a for a, _ in v) / sec[g] / 1e3:5.0f} {60 * len(v) / sec[g]:5.0f} {n[len(n) // 10] / 1e3 if n else 0:5.0f}/{st.median(n) / 1e3 if n else 0:5.0f} {100 * sum(c for _, c in v) / max(1, len(v)):3.0f}%")
    print(f"{q:8} {str(NM.get(q))[:24]:24} | " + " | ".join(o))
