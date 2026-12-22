"""damage.py: is the projected damage right? Per gather: the logged ratio (outcome damage over proj_damage), then the same seconds against the same seconds."""
from lib import *
L = BEFORE(); G = [f for f in F if met(f)]; print("entries with health:", {e: round(h / 1e6, 1) for e, h in HP.items()})
def report(name, X):
    a, b, c, e, g = [], [], [], [], []
    for f in X:
        end = min([f["o"]["fight_s"]] + ([died(f)] if died(f) is not None else [])); stand = stood(f); n = int(end)
        if f["o"].get("proj_damage") and f["o"].get("damage"): a.append(f["o"]["damage"] / f["o"]["proj_damage"])
        rec = [0.0] * 200
        for s, who, u, en, x in f["done"]:
            if 0 <= s < min(end, 200): rec[int(s)] += x
        if stand is None or n < 10: continue
        cv = curve(L, f, draw=max(stand, 0)); i = int(stand); w = min(20, n - i)
        if w >= 8 and sum(cv[i:i + w]) > 0: b.append(sum(rec[i:i + w]) / sum(cv[i:i + w]))
        if f["o"]["outcome"] == "kill" and died(f) is None:
            r = ask(L, f, draw=max(stand, 0)); r[0] and c.append(f["o"]["fight_s"] / r[0]); f["d"]["proj_kill_s"] > 0 and e.append(f["o"]["fight_s"] / f["d"]["proj_kill_s"])
            tot = sum(rec[:n]); mean = tot / n; g.append(mean / (sum(cv[:n]) / max(1, n)) if sum(cv[:n]) else 0)
    p = lambda v: f"{len(v):3d} " + "/".join(f"{x:.2f}" for x in q(v, .1, .5, .9)); print(f"{name:22s}| logged {p(a)} | 20 s from the stand {p(b)} | fight over projected kill, met creatures {p(c)} | over the decide row's {p(e)}")
print("recorded over projected, 10/50/90 %, before the first death")
report("first gathers, all", [f for f in G if f["d"]["seq"] == 1])
for lv in (20, 24):
    for s in ("1-3", "4-7", "8-11", "12+"): report(f"+{lv} {s}", [f for f in G if f["level"] == lv and size(len(met(f))) == s])
report("run 4, first", [f for f in G if f["set"] == "p4" and f["d"]["seq"] == 1]); report("run 4, later", [f for f in G if f["set"] == "p4" and f["d"]["seq"] > 1])
