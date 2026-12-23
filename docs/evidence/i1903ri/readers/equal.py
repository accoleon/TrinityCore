"""equal.py S.pkl: is the comparison equal? creature health by entry, trash seconds, creatures alive, damage a second by creatures alive, the mix and the rate taken apart."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S)
def health(ss):
    H = C.defaultdict(list)
    for x in ss:
        q = C.Counter()
        for d in x.s["d"]: q[d[5]] += d[3]
        for g in x.kill: H[x.ent[g]].append(q[g])
    return H
H = {k: health(v) for k, v in G.items()}
print("creature health (damage taken by the ones killed, median, M): entry | n in the +24 log | " + " | ".join(G))
for e, v in sorted(H["log +24"].items(), key=lambda q: -sum(q[1]))[:22]: print(e, "|", len(v), "|", " | ".join(f"{st.median(H[k][e]) / 1e6:.1f} ({len(H[k][e])})" if H[k].get(e) else "-" for k in G))
RH = {k: sum(st.median(H[k][e]) * len(H["log +24"][e]) for e in H["log +24"] if H[k].get(e)) / sum(st.median(H["log +24"][e]) * len(H["log +24"][e]) for e in H["log +24"] if H[k].get(e)) for k in G}
print("health against the +24 log, weighted by its kills:", {k: round(v, 3) for k, v in RH.items()})
bins = [(1, 1), (2, 3), (4, 5), (6, 7), (8, 10), (11, 14), (15, 40)]; tab = {}
for k, ss in G.items():
    n = C.Counter(); D = C.Counter(); tot = 0
    for x in ss:
        for i in x.trash:
            a = len(x.alive[i]); b = next((j for j, (p, q) in enumerate(bins) if p <= a <= q), None)
            if b is None: b = 0
            n[b] += 1; D[b] += sum(x.dmg[s][i] for s in lib.SPECS)
    tab[k] = (n, D, len(ss)); 
print("\ntrash: seconds a key, share by creatures alive, k/s at that number"); print("side | s a key | damage a key G | k/s | " + " | ".join(f"{a}-{b}" for a, b in bins))
for k, (n, D, m) in tab.items(): print(k, "|", round(sum(n.values()) / m), "|", round(sum(D.values()) / m / 1e9, 2), "|", round(sum(D.values()) / sum(n.values()) / 1e3), "|", " | ".join(f"{100 * n[b] / sum(n.values()):.0f}% {D[b] / n[b] / 1e3 if n[b] else 0:.0f}" for b in range(len(bins))))
def rate(m, r): 
    N = sum(m.values()); return sum(m[b] / N * r[1][b] / max(1, r[0][b]) for b in m) / 1e3
for ref in ("log +24", "log +21"):
    for k in list(G)[2:]: print(f"{k} beside {ref}: {rate(tab[k][0], tab[k]) / rate(tab[ref][0], tab[ref]):.2f}; the log's rates on our mix {rate(tab[k][0], tab[ref]) / rate(tab[ref][0], tab[ref]):.2f} (mix), ours beside the log on our mix {rate(tab[k][0], tab[k]) / rate(tab[k][0], tab[ref]):.2f} (rate)")
