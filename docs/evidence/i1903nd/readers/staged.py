"""staged.py DB START_MS SECONDS: the four staged groups of three: critical share per heal, Consecration strikes per Judgment, Greater Judgment's absorbs, Lay on Hands, casts a minute."""
import sqlite3, sys, json, collections as C, statistics as st, os
N = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "names.json"))); nm = lambda s: N.get(str(s), s)
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); a = int(sys.argv[2]); S = int(sys.argv[3]); n = dict(c.execute("select guid,name from bot"))
E = [(g, t, f, y, json.loads(p)) for g, t, f, y, p in c.execute("select guid,t,feature,type,payload from event where t between ? and ? order by t", (a, a + S * 1000)) if (n.get(g) or "").startswith("Braevw")]
H = C.defaultdict(list)
for g, t, f, y, d in E:
    if (f, y) == ("heal", "done"): H[d["spell"]].append((d["amount"], d["crit"]))
print("heals: count, median non-critical, critical %")
for s, v in sorted(H.items(), key=lambda x: -sum(a for a, _ in x[1])):
    if len(v) > 9: print(f"  {s} {nm(s)}: {len(v)}, {st.median([a for a, k in v if not k] or [0])/1e3:.1f}k, {100*sum(k for _, k in v)/len(v):.0f}")
K = C.Counter((g, d["spell"]) for g, t, f, y, d in E if f == "rotation" and y in ("cast_verified", "cast_unverified")); J = sum(v for (g, s), v in K.items() if s in (275773, 1241413))
T = C.defaultdict(list)
for g, t, f, y, d in E:
    if (f, y) == ("damage", "done") and d["spell"] == 81297: T[g].append((t, d["amount"]))
strikes = sum(1 + sum(b[0] - x[0] > 25 for x, b in zip(v, v[1:])) for v in T.values()); print(f"Consecration: {J} Judgments, {strikes} strikes = {strikes/max(J,1):.1f} a Judgment, {sum(map(len,T.values()))} hits")
ab = [int(p.split(":")[1]) for g, t, f, y, d in E if (f, y) == ("damage", "taken") for p in d.get("absorbs", "").split(",") if p.startswith("414019:")]; print("Greater Judgment absorbs k", sorted(round(x / 1e3) for x in ab))
print("Lay on Hands", [(n[g], d["target"], round(d["now_pct"])) for g, t, f, y, d in E if (f, y) == ("heal", "cast") and d["spell"] == 633], K and sum(v for (g, s), v in K.items() if s == 633))
q = C.Counter()
for (g, s), v in K.items(): q[s] += v
print("casts a minute a paladin", {nm(s): round(v / 12 / S * 60, 1) for s, v in q.most_common(14)})
