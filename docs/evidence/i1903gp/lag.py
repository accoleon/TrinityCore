"""lag.py: how long a member's losses stay unhealed: +24, each second before the first death: the health the members other than the tank miss, over the loss a second the rows of the standing creatures project
for one of them (its `other_dps`, the party's reach): seconds of loss, least squares through 0, by half; the Spirit of Hunger's own part left out as the drop line does (rows without a Spirit), and all."""
from model import *
def rows():
    for f, c in CASES:
        if f["level"] != 24: continue
        end = f["deaths"][0][0] - .5 if f["deaths"] else f["o"]["fight_s"]; L = [l for l in f["life"].values() if l[2] in HP]; ro = sum(b[3] for b in c["body"] if not b[0]) / 4; H = {}; mx = {}
        for m in f["role"]:
            if m == f["tank"]: continue
            H[m] = sorted([(t[0], 0, t[7], t[8]) for t in f["taken"] if t[1] == m and t[8]] + [(h[0], 1, h[3], 0) for h in f["heals"] if h[2] == m]); mx[m] = next((e[3] for e in H[m] if e[3]), 1.05e6)
        cur = dict(mx); i = {m: 0 for m in H}
        for s in range(0, int(max(end, 0)) + 1):
            for m, v in H.items():
                while i[m] < len(v) and v[i[m]][0] <= s: e = v[i[m]]; cur[m] = e[2] if not e[1] else min(mx[m], cur[m] + e[2]); i[m] += 1
            al = [l[2] for l in L if l[0] <= s <= l[1]]; miss = sorted(mx[m] - cur[m] for m in cur)
            if al and miss: yield f["half"], len(al), 245855 in al, sum(c["rows"][e][1] for e in al) * ro, st.mean(miss), miss[-1]
if __name__ == "__main__":
    R = list(rows())
    for nm, sel in (("no Spirit", lambda r: not r[2]), ("all", lambda r: True), ("8 and more standing", lambda r: r[1] >= 8)):
        for h in (0, 1):
            x = [r for r in R if r[0] == h and sel(r) and r[3] > 0]; d = sum(r[3] ** 2 for r in x)
            print(f"{nm}, half {h}, {len(x)} s: the mean member misses {sum(r[3] * r[4] for r in x) / d:.1f} s of its loss, the lowest {sum(r[3] * r[5] for r in x) / d:.1f} s")
