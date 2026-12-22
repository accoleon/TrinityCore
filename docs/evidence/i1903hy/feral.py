"""feral.py DB RUNS: the Feral at The Hoardmonger in the first pull of each party until the first death, beside the +24 reference (mplus-ref 26582959).
Per party: damage a second on the boss (reference over the same seconds), finishers a minute. Then the global cooldowns a minute and the seconds lost in gaps
from 120 s on; Skull Bash after a bellow (seconds from the hit to it and to the next damaging ability); what answers each bellow from the fifth."""
import collections, json, statistics as st, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
OFFG = {"Tiger's Fury", "Skull Bash", "Incarnation: Avatar of Ashamane", "Voracious Heart of Ula'tek", "Prowl", "Barkskin", "Survival Instincts", "Shadowmeld",
        "Potion of Recklessness", "Tiger Dash", "Heart of the Wild"}
FIN = {22568, 441591, 285381, 1079}; BELLOW = {1234681, 1235125}; NAME = {22842: "FR", 5487: "Bear", 22812: "Bark", 61336: "SI", 106839: "Skull"}
def budget(rows, secs):
    r = []
    for x in sorted(rows):
        if x[1] not in OFFG and (not r or x[0] - r[-1][0] > .4): r.append(x)
    return collections.Counter(x[1] for x in r), sum(b[0] - a[0] - 1.02 for a, b in zip(r, r[1:]) if b[0] - a[0] > 1.3)
if __name__ == "__main__":
    c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); sp = mpc.Spells(); rd, rc = R["Feral"]
    tot = [0, 0, 0]; B = collections.Counter(); G = S = 0.; lines = []; back = []; bear = 0
    for k, t, m, o, run in pulls:
        g = next(x for x, y in m.items() if y == "Feral"); d, _ = events(c, run, g, o, o + t * 1e3); w = min(t, RL)
        casts, taken = [], []
        for tt, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified','taken') and t between ? and ? order by t", (run, g, o, o + t * 1e3 + 500)):
            p = json.loads(p)
            if ty == "taken":
                if p.get("spell") in BELLOW and p.get("kind") != "periodic": taken.append((tt - o) / 1e3)
            elif p.get("why") not in mpc.NOT_CAST: casts.append(((tt - o - p.get("read_ms", 300)) / 1e3, p["spell"]))
        a, b = sum(e[2] for e in d if e[0] <= w) / w, sum(e[2] for e in rd if e[0] <= w) / w; tot = [tot[0] + a * w, tot[1] + b * w, tot[2] + w]
        print(f"{k} {t:4.0f} s  {a / 1e3:4.0f}k, reference {b / 1e3:4.0f}k; finishers a minute {sum(s in FIN for x, s in casts if x < t) / t * 60:4.1f}, reference {sum(s in FIN for x, s in rc if x < w) / w * 60:4.1f}")
        if t > 140:
            n, gap = budget([(x, sp.name(s)) for x, s in casts if 120 <= x <= t], t - 120); B += n; G += gap; S += t - 120
        for i, x in enumerate(taken):
            near = [(y, s) for y, s in casts if x - 17 < y < x + 12 and s in NAME]
            if any(s == 5487 and -2 < y - x < 0.3 for y, s in near):
                bear += 1; sk = [y - x for y, s in near if s == 106839 and 0 <= y - x < 4]; nx = [y - x for y, s in casts if y > x and s in FIN | {5221, 1822, 1243807}]
                back.append((sk[0] if sk else None, min(nx) if nx else None))
            if i >= 4: lines.append(f"  {k} bellow {i + 1} at {x:.0f}: " + ", ".join(f"{NAME[s]} {y - x:+.1f}" for y, s in near) + ("  first death" if t - x < 12 and t < x + 12 else ""))
    print(f"all  {tot[0] / tot[2] / 1e3:.0f}k, reference {tot[1] / tot[2] / 1e3:.0f}k")
    print("global cooldowns a minute from 120 s:", {n: round(v / S * 60, 1) for n, v in B.most_common()}, f"sum {sum(B.values()) / S * 60:.1f}; lost in gaps {G / S * 60:.1f} s a minute")
    n, gap = budget([(x, sp.name(s)) for x, s in rc if 120 <= x], RL - 120)
    print("reference:", {a: round(v / (RL - 120) * 60, 1) for a, v in n.most_common()}, f"sum {sum(n.values()) / (RL - 120) * 60:.1f}; lost in gaps {gap / (RL - 120) * 60:.1f} s a minute")
    s = [a for a, b in back if a is not None]; w = [b for a, b in back if b is not None]
    print(f"bellows taken in Bear Form {bear}, Skull Bash within 4 s after {len(s)} (median {st.median(s) if s else 0:.1f} s); next damaging ability after a median {st.median(w):.1f} s")
    print("\n".join(lines))
