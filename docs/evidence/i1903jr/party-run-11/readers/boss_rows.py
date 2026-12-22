"""boss_rows.py PULLS.pkl (i1903iq/readers/extract.py, +24): The Hoardmonger: pulls and kills, raid cooldown at bellows 4, 5 and 7 (cast -12 to +8 s of the bellow),
the Feral's Barkskin used 0 to 8 s after a bellow, deaths by cause (bellow: within 9 s of one; throw: a 1234734 hit in the last 6 s; else the last damaging spell), Feral deaths."""
import sys, pickle, collections as C
P = pickle.load(open(sys.argv[1], "rb"))
A = C.Counter(); cause = C.Counter()
for p in P:
    A["pulls"] += 1; A["kills"] += p["res"] == "kill"
    raid = [x for x, s, k in p["raid"] if k != "Ascendance"]
    for n in (4, 5, 7):
        if len(p["bel"]) >= n:
            b = p["bel"][n - 1]; A["r%d" % n] += 1; A["c%d" % n] += any(-12 < x - b < 8 for x in raid)
    bark = []
    for x, s, k in sorted(p["own"]):
        if s == "Feral" and k == "Barkskin" and (not bark or x - bark[-1] > 8): bark.append(x)
    A["bark"] += len(bark); A["bark_after"] += sum(any(0 <= x - b < 8 for b in p["bel"]) for x in bark)
    for t, m in p["died"]:
        if t > p["dur"] + 1: continue
        hits = [e for e in p["taken"] if e[1] == m and t - 6 <= e[0] <= t + .3]
        if any(b - .5 < t < b + 9 for b in p["bel"]): c = "bellow"
        elif any(e[2] == 1234734 for e in hits): c = "throw"
        else: c = "other %s" % (hits[-1][2] if hits else "-")
        cause[c] += 1; A["deaths"] += 1; A["feral"] += m == "Feral"
print("pulls", A["pulls"], "kills", A["kills"], "| raid cooldown/reached: bellow 4 %d/%d, 5 %d/%d, 7 %d/%d" % (A["c4"], A["r4"], A["c5"], A["r5"], A["c7"], A["r7"]),
      "| Barkskin 0-8 s after a bellow %d of %d" % (A["bark_after"], A["bark"]), "| deaths", A["deaths"], dict(cause.most_common()), "| Feral deaths", A["feral"])
