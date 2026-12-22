"""replay.py: what this build would have learned from the recorded segments: the rows (a fight takes at most SHARE of one) and each party's reach (REACH, standing for PRIOR s), at every decision. STATE[set, run, group, seq] = (rows, tank reach, other reach)."""
import json, sqlite3
from lib import *
RUNS = {"hc": (3, 4, 5), "hl": (3, 4, 5, 6, 7), "hn": (3, 5), "hr12": (6, 7), "hr3": (9,), "hs": (3, 4), "p3": (2,), "p4": (3,)}
def states(SHARE=.1, REACH=.37, PRIOR=300.0, TOP=600.0):
    S = {}
    for k, rs in RUNS.items():
        c = sqlite3.connect(f"file:{TMP}/{k}.sqlite?mode=ro", uri=True); R = {}; W = {}
        for r in rs:
            M = {}
            for p, in c.execute("select payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' order by id", (r,)):
                p = json.loads(p); g = p["group"]; m = M.setdefault(g, [REACH, PRIOR, 1.0, PRIOR])
                if p["result"] == "incoming" and p["entry"] in SEED:
                    e, lv = p["entry"], p["key_level"]; z = mult(lv) / mult(24); row = R.setdefault((e, lv), [SEED[e][0] * z, SEED[e][1] * z]); w = W.get((e, lv), 60.0); a = min(SHARE, p["creature_s"] / (w + p["creature_s"]))
                    row[0] += (p["tank_dps"] - row[0]) * a; row[1] += (p["other_dps"] - row[1]) * a; W[e, lv] = min(600.0, w + p["creature_s"])
                elif p["result"] == "learn":
                    for i, a, b in ((0, "tank_lost", "tank_proj_raw"), (2, "other_lost", "other_proj_raw")):
                        if p[a] > 0 and p[b] > 0: z = min(3, max(.02, p[a] / p[b])); m[i] = (m[i] * m[i + 1] + z * p["seconds"]) / (m[i + 1] + p["seconds"]); m[i + 1] = min(TOP, m[i + 1] + p["seconds"])
                elif p["result"] == "decide": S[k, r, g, p["seq"]] = ({e: tuple(v) for (e, lv), v in R.items() if lv == p["key_level"]}, m[0], m[2])
    return S
def as_now(S, G):
    """the gathers with the rows and the reach this build would have held"""
    out = []
    for f in G:
        rw, t, o = S[f["set"], f["key"][1], f["key"][2], f["d"]["seq"]]; g = dict(f, d=dict(f["d"], tank_reach=t, other_reach=o)); k = mult(f["level"]) / mult(24); R = {e: [v[0] * k, v[1] * k, (v[2] or 10 * v[1]) * k, v[3], max(v[4], 0) * k] for e, v in SEED.items()}
        for e, v in rw.items(): R[e][0], R[e][1] = v
        g["R"] = R; out.append(g)
    return out
