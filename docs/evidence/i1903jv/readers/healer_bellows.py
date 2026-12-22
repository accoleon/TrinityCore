#!/usr/bin/env python3
"""healer_bellows.py ARCHIVE.sqlite [LETTER...]: the healer at each bellow of the +24 first pulls: health before, the lowest in the 6 s after (0: died), the mark of what stood or was
cast (A Astral Shift, S Spirit Link, H Healing Tide, R Rallying Cry, p its potion); then per bellow the median lowest with and without Astral Shift"""
import collections, json, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); letters = sys.argv[2:]; W = {98008: "S", 108280: "H", 97462: "R"}; T_ = collections.defaultdict(list); seen = set()
key = {(r, json.loads(p)["instance_id"]): json.loads(p)["level"] for r, p in c.execute("select run_id,payload from event where feature='run' and type='keystone'") if json.loads(p)["result"] == "running"}
for i, run, ins, a, b in c.execute("select id,run_id,instance_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
    nm = {g: n for g, n in c.execute("select guid,name from encounter_player where encounter=?", (i,))}; s = next(iter(nm.values()))[-2:]
    if (run, s) in seen or letters and s[0] not in letters or key.get((run, ins)) != 24: continue
    seen.add((run, s)); K = next(g for g, n in nm.items() if n.startswith("Kuko")); q = ",".join(map(str, nm))
    R = [(t, g, f, ty, json.loads(p)) for t, g, f, ty, p in c.execute(f"select t,guid,feature,type,payload from event indexed by event_guid_t where run_id=? and guid in ({q}) and t between ? and ? and (feature='damage' and type='taken' or feature='metrics' and type='aura' or feature='rotation' and type in ('cast_verified','cast_unverified') or feature='cooldown' and type='cast' or feature='consumable' and type='used') order by t,id", (run, a - 13000, b + 500))]
    hits, out = [], []
    for t, g, f, ty, d in R:
        if f == "damage" and d["spell"] in (1234681, 1235125) and t >= a and (not hits or t - hits[-1] > 15000): hits.append(t)
    own = [(t, d) for t, g, f, ty, d in R if g == K and f == "damage" and d.get("max_hp")]; gone = min([t for t, d in own if d.get("killed")], default=10**15)
    for n, h in enumerate(hits, 1):
        if h > gone: break
        w = [d for t, d in own if h <= t <= h + 6000]
        if not w: continue
        low = 0 if gone <= h + 6000 else min(100 * d["hp"] / d["max_hp"] for d in w)
        m = "A" if any(g == K and f == "metrics" and d["spell"] == 108271 and d["what"] == "apply" and h - 12000 <= t <= h for t, g, f, ty, d in R) else ""
        m += "".join(sorted({W[d["spell"]] for t, g, f, ty, d in R if f in ("rotation", "cooldown") and d.get("spell") in W and h - 5000 <= t <= h + 4000}))
        m += "p" if any(g == K and f == "consumable" and d.get("item") == 271884 and h - 500 <= t <= h + 6000 for t, g, f, ty, d in R) else ""
        x = w[0]; before = round(100 * (x["hp"] + x["health_removed"]) / x["max_hp"]); out.append(f"{before}>{low:.0f}{m and ' ' + m}"); T_[n].append((low, m))
    print(s, " | ".join(out))
for n, v in T_.items():
    f = lambda w: f"{len(w)}: median {st.median(w):.0f}, worst {min(w):.0f}, at 10 or less {sum(x <= 10 for x in w)}" if w else "0"
    print("bellow", n, "with Astral Shift", f([x for x, m in v if "A" in m]), "| without", f([x for x, m in v if "A" not in m]), "|", dict(collections.Counter(m.replace("p", "") or "-" for x, m in v)))
