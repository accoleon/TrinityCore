"""usage: python3 ledger_ours.py ARCHIVE.db:RUN,RUN ...: our Hoardmonger pulls to the first death (archives of builds before the fixes merged here): hits a minute and damage a hit of each member, the length of a
Bonespiked stay, and how far members stand from one another (rows of two members within a second)."""
import collections, math, os, statistics as st, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
sys.dont_write_bytecode = True
import hoardlib as h
NM = {1235405: "Bonespiked", 1234846: "Toxic Spores", 1234734: "Spoiled Supplies", 1245593: "Putrid Burst"}
n = collections.Counter(); amount = collections.Counter(); al = collections.Counter(); pairs = []; heal = []; pulls = 0
for a in sys.argv[1:]:
    con, runs = h.connect(a)
    for p in h.pulls(con, runs):
        if len(p["members"]) < 5: continue
        dead = {}; pulls += 1; P = []
        for t, g, _ in p["deaths"]: dead.setdefault(g, t)
        first = min(dead.values(), default=(p["end"] - p["start"]) / 1000); stop = p["start"] + first * 1000 + 50
        for g, s in p["members"].items():
            al[s] += first
            for t, x, y, k, d in h.rows(con, g, p["start"], stop, ["Combat.damage.taken"]):
                m = NM.get(d["spell"])
                if m: n[s, m] += 1; amount[s, m] += d["damage"] + d.get("absorbed", 0)
                if x is not None: P.append((t, s, x, y))
        P.sort()
        for i, (t, s, x, y) in enumerate(P):
            for u, r, v, w in P[i + 1:i + 40]:
                if u - t > 1000: break
                if r != s: pairs.append(math.hypot(x - v, y - w)); "Resto" in (r, s) and heal.append(pairs[-1])
print(f"{pulls} pulls, {sum(al.values()) / 5:.0f} s to the first death")
for m in NM.values(): print(f"{m:17}" + "".join(f" {s} {60 * n[s, m] / al[s]:5.2f}/min of {amount[s, m] / max(1, n[s, m]) / 1e3:4.0f}k" for s in al))
q = lambda v: f"median {st.median(v):.1f} yd, 90% {sorted(v)[int(.9 * len(v))]:.1f} ({len(v)})"
print("between two members:", q(pairs)); print("member to healer:", q(heal))
