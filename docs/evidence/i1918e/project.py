"""Projects the recovery seconds of the extracted rows (deaths.sqlite) onto the changed lane, one recovery at a time.

usage: project.py deaths.sqlite
What each part takes off, all from the row's own clocks:
  hold       the wipe hold ends RESET_S after the last death of the wipe (or when the last member stood up), not later than it did
  relocated  a member's 20 s stall at a link becomes the crossing (LINK_S), at a gap no link joins its walk (GAP_S)
  way        a wipe in the dream walks from the checkpoint of its place, not from the hub (straight lines x WIND at RUN yd/s)
  battle res a death outside a wipe with a charge is raised in the fight: the party resumes TAIL_S after the fight, when it did later
A projection: it keeps every other wait, and does not see that a raised member changes the fight."""
import collections, json, math, sqlite3, statistics as st, sys
RESET_S, LINK_S, GAP_S, WIND, RUN = 10.0, 5.0, 3.0, 1.3, 7.0
HUB, PYRE, WING, PAST = (4411, -4920), (4480.7, -4912), (4349.8, -4951.1), (4252, -5284)
db = sqlite3.connect(sys.argv[1])
rows = collections.defaultdict(list)
for src, run, t, name, f, ty, p in db.execute("select src,run,t,name,feature,type,payload from event order by t"):
    if name and len(name) > 2: rows[src, run, name[-2:]].append((t / 1000, name, f, ty, json.loads(p)))
far = lambda a, b: math.hypot(a[0] - b[0], a[1] - b[1]) * WIND / RUN
def way_saved(x, y, z):
    if z < 40 and y > -5100: return 0.0                                   # the hub's own floor: not in the dream
    old = far(HUB, PYRE) + LINK_S + far(WING, (x, y))
    past = y < -5270 or (x > 4400 and y < -5050)                          # past The Hoardmonger's arena
    return max(0.0, old - far(PAST if past else WING, (x, y)))
R = []
for key, ev in rows.items():
    cur = None; charges = {}
    for t, n, f, ty, d in ev:
        if f == "recovery" and ty == "start":
            cur = dict(t0=t, wipe=False, died=[t], up=[], hold=None, reloc=collections.defaultdict(float), way=0.0, trash=[], clear=None); R.append(cur); continue
        if not cur: continue
        if "resume" not in cur:
            if f == "death" and ty == "died": cur["died"].append(t)
            if f == "death" and ty == "revived": cur["up"].append(t)
            if f == "pull" and ty == "pull" and d.get("result") == "cleared" and not cur["clear"]: cur["clear"] = t
            if f == "recovery":
                if ty == "call": cur["trash"].append(bool(d["charges"] and d["battle_res_ready"] and d["party_in_combat"] and not d["encounter"]) or d["call"] != "wait_res")
                if ty == "point" and d.get("why") == "wipe": cur["wipe"] = True; cur["twipe"] = t; cur["way"] = way_saved(d["x"], d["y"], d["z"])
                if ty == "wipe_hold_end": cur["hold"] = t
                if ty == "relocated": cur["reloc"][n] += (20 - LINK_S) if d.get("yd", 0) > 40 else (20 - GAP_S)
                if ty == "resume": cur["resume"] = t
        elif f == "pull" and ty == "pull" and d.get("result") == "pulling": cur["pull"] = t; cur = None
med = lambda v: f"{st.median(v):6.1f}"
W = [r for r in R if r["wipe"] and "pull" in r]; part = collections.defaultdict(list)
for r in W:
    hold = max(0.0, r["hold"] - max([t for t in r["died"] if t <= r["hold"]] + [0]) - RESET_S) if r["hold"] else 0.0
    if r["hold"]: hold = min(hold, max(0.0, r["hold"] - max([u for u in r["up"] if u <= r["hold"]] + [r["t0"]])))
    rel = max(r["reloc"].values(), default=0.0)
    r["new"] = max(r["resume"] - r["t0"] - hold - rel - r["way"], 0) + r["pull"] - r["resume"]
    for k, v in (("hold", hold), ("relocated", rel), ("way", r["way"])): part[k].append(v)
print(f"wipe: n={len(W)}, s from the first death to the next pull: median {med([r['pull'] - r['t0'] for r in W])} -> {med([r['new'] for r in W])}; "
      f"from the wipe: {med([r['pull'] - r['twipe'] for r in W])} -> {med([r['new'] - (r['twipe'] - r['t0']) for r in W])}")
for k, v in part.items(): print(f"   {k:10s} saves something in {sum(x > 0.5 for x in v)} of {len(v)}, mean {st.mean(v):.1f} s, median of those {med([x for x in v if x > 0.5] or [0])}")
S = [r for r in R if not r["wipe"] and "pull" in r]
tail = st.median(r["resume"] - max(r["up"]) for r in S if r["up"])
for r in S:
    r["new"] = r["pull"] - r["t0"]
    if r["clear"] and r["clear"] < r["resume"] and all(r["trash"]): r["new"] = min(r["new"], r["clear"] - r["t0"] + tail + r["pull"] - r["resume"])
print(f"no wipe: n={len(S)}, first death to the next pull: median {med([r['pull'] - r['t0'] for r in S])} -> {med([r['new'] for r in S])} (tail {tail:.1f} s); changed {sum(r['new'] < r['pull'] - r['t0'] - .5 for r in S)}")
