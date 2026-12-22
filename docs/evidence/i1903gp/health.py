"""health.py: +24: the health of the members other than the tank each second before the first death, by creatures standing and whether a Spirit of Hunger stands: the lowest member's share of its maximum, 10/25/50%, their mean,
and the share of windows (a hit on a member, 5 s) whose drop took more than the member had. Health: after each hit as recorded, healing added."""
from common import *
from hazard import bin_, BINS
if __name__ == "__main__":
    lo = collections.defaultdict(list); mean = collections.defaultdict(list)
    for f in ALL():
        if f["level"] != 24: continue
        end = f["deaths"][0][0] - .5 if f["deaths"] else f["o"]["fight_s"]; L = [l for l in f["life"].values() if l[2] in NAME]; H = {}
        for m, r in f["role"].items():
            if m == f["tank"]: continue
            ev = sorted([(t[0], 0, t[7], t[8]) for t in f["taken"] if t[1] == m and t[8]] + [(h[0], 1, h[3], 0) for h in f["heals"] if h[2] == m]); H[m] = ev
        cur = {m: 1.0 for m in H}; mx = {m: next((e[3] for e in v if e[3]), 1.05e6) for m, v in H.items()}; i = {m: 0 for m in H}
        for s in range(0, int(max(end, 0)) + 1):
            for m, v in H.items():
                while i[m] < len(v) and v[i[m]][0] <= s:
                    e = v[i[m]]; cur[m] = e[2] / e[3] if not e[1] else min(1, cur[m] + e[2] / mx[m]); i[m] += 1
            al = [l[2] for l in L if l[0] <= s <= l[1]]
            if al and cur: k = (bin_(len(al)), 245855 in al); lo[k].append(min(cur.values())); mean[k].append(st.mean(cur.values()))
    for k in sorted(lo): print(f"{BINS[k[0]][0]}-{BINS[k[0]][1]} standing {'with' if k[1] else 'without'} a Spirit, {len(lo[k])} s: lowest member 10/25/50% " + "/".join("%.2f" % x for x in q(lo[k], .1, .25, .5)) + f"; mean of the four {st.mean(mean[k]):.2f}")
