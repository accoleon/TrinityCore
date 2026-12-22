"""spec.py PICKLES REF.json: damage on creatures and effective healing (absorbs apart) per in-combat second by specialization, whole run and per stretch, medians of the parties beside the reference (+24).
In combat: keys.py's fight seconds of the party. A stretch a party did not finish counts to the end of its key."""
import sys, json, collections as C, statistics as st
import mj, keys
RF = json.load(open(sys.argv[2])); L = list(mj.load(sys.argv[1])); SEG = keys.STR + ["trash", "whole run"]
def table(m, fights, end, done, heal):
    sec = C.Counter(); D = C.Counter(); H = C.Counter()
    def seg(t):
        for i in range(6):
            if m[i] is not None and m[i] <= t and (m[i + 1] is None or t < m[i + 1]): return i
    F = keys.spans([x for a, b in fights for x in (a, b)], 0) if 0 else fights
    for a, b in F:
        for k in range(int(a * 2), int(b * 2) + 1):
            i = seg(k / 2)
            if i is not None and k / 2 <= end:
                for j in (keys.STR[i], "whole run") + (("trash",) if i % 2 == 0 else ()): sec[j] += .5
    for S, rows in ((D, done), (H, heal)):
        for t, who, v in rows:
            i = seg(t)
            if i is not None and t <= end:
                for j in (keys.STR[i], "whole run") + (("trash",) if i % 2 == 0 else ()): S[j, who] += v
    return sec, D, H
T = []
for P in L:
    o = keys.build(P); m = keys.marks(o["kill"], o["end"]); mem = P["mem"]
    for i in range(1, 7):   # a boss pulled and not killed: its stretch starts at the first pull
        pass
    T.append((P, *table(m, o["fights"], o["end"], [(e[0], mem[e[1]], e[4]["amount"]) for e in P["ev"] if e[2] == "damage" and e[3] == "done" and e[4].get("target_entry") and e[1] in mem],
                        [(e[0], mem[e[1]], e[4].get("effective") or 0) for e in P["ev"] if e[2] == "heal" and e[3] == "done" and e[1] in mem])))
tb = {241812: "The Hoardmonger", 244100: "Sentinel of Winter", 246404: "Nalorakk"}; rk = {b: (min(x[0] for x in RF["done"] if x[2] == e), max(x[0] for x in RF["done"] if x[2] == e)) for e, b in tb.items()}
rm = keys.marks(rk, 0); rf = keys.spans([x[0] for x in RF["done"]] + [x[0] for x in RF["taken"] if x[2]]); R = table(rm, rf, 1e9, [(x[0], x[1], x[5]) for x in RF["done"]], [(x[0], x[1], x[4]) for x in RF["heal"] if not x[5]])
for nm, ix, sel in (("damage k a second", 1, ["Blood", "Holy", "Arms", "Elemental", "Subtlety", "party"]), ("effective healing k a second", 2, ["Holy", "Blood", "party"])):
    print(f"\n{nm}: reference | +20 a parties | ratio | +24 b parties | ratio (n)")
    for who in sel:
        for j in SEG:
            def v(sec, S): return (sum(S[j, w] for w in ("Blood", "Holy", "Arms", "Elemental", "Subtlety")) if who == "party" else S[j, who]) / sec[j] / 1e3 if sec[j] >= 20 else None
            r = v(R[0], R[ix]); c = []
            for g in "ab":
                q = [x for x in (v(t[1], t[1 + ix]) for t in T if t[0]["s"][0] == g) if x is not None]; c.append(f"{st.median(q):.0f} [{' '.join('%.0f' % x for x in q)}] | {st.median(q) / r:.2f} ({len(q)})" if q and r else "- | -")
            print(f"{who:9} {j:14} | {r or 0:.0f} | {c[0]} | {c[1]}")
print("\nearlier group (c), k a second whole run:", {w: [round(t[2]["whole run", w] / max(1, t[1]["whole run"]) / 1e3) for t in T if t[0]["s"][0] == "c"] for w in ("Brewmaster", "Restoration", "Feral", "ArmsOld", "Outlaw")})
