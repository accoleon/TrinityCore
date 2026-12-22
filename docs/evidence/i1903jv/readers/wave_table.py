#!/usr/bin/env python3
"""wave_table.py ARCHIVE.sqlite [LETTER...]: every first pull of The Hoardmonger in a slice's event archive, by keystone level. Per pull: the result, its length,
the deaths, the first death, the lowest health of anyone before the first death and in which cycle, the healer's mana at 120 / 180 / 240 s, its casts a minute, its
potion, the lowest health at each bellow and volley; then the counts by level."""
import collections, json, sqlite3, statistics as st, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); letters = sys.argv[2:]
NM = {1064: "CH", 8004: "HW", 61295: "RT", 444995: "Surg", 5394: "HST"}; S = collections.defaultdict(list)
key = {}
for r, p in c.execute("select run_id,payload from event where feature='run' and type='keystone'"):
    d = json.loads(p)
    if d["result"] == "running": key[r, d["instance_id"]] = d["level"]
seen = set()
for i, run, ins, a, b, res in c.execute("select id,run_id,instance_id,opened_ms,ended_ms,result from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
    nm = {g: n for g, n in c.execute("select guid,name from encounter_player where encounter=?", (i,))}
    sfx = next(iter(nm.values()))[-2:]
    if (run, sfx) in seen or letters and sfx[0] not in letters: continue
    seen.add((run, sfx)); lv = key.get((run, ins), 0); K = next(g for g, n in nm.items() if n.startswith("Kuko")); q = ",".join(map(str, nm))
    T = [(t, g, json.loads(p)) for t, g, p in c.execute(f"select t,guid,payload from event indexed by event_guid_t where run_id=? and guid in ({q}) and t between ? and ? and feature='damage' and type='taken' order by t,id", (run, a, b + 500))]
    dead = [(t, nm[g][:4], d["spell"]) for t, g, d in T if d.get("killed")]; fd = dead[0][0] if dead else b
    low = min(((100 * d["hp"] / d["max_hp"], round((t - a) / 1000), nm[g][:4]) for t, g, d in T if t < fd and d.get("max_hp")), default=(100, 0, ""))
    C = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified') order by t", (run, K, a, fd))]
    mana = []
    for at in (120, 180, 240):
        v = [d["power_before"] for t, d in C if t <= a + at * 1000 and d.get("power_before", 0) > 1000]
        mana.append(round(v[-1] / 1000) if v and fd >= a + at * 1000 else None)
    n = collections.Counter({77472: 8004}.get(d["spell"], d["spell"]) for t, d in C); m = (fd - a) / 60000
    pot = [round((t - a) / 1000) for t, p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='consumable' and type='used'", (run, K, a + 2000, b)) if json.loads(p).get("item") == 271884]
    def lows(spells):
        out, last = [], -10**9
        for t, g, d in T:
            if d["spell"] in spells and t - last > 15000:
                last = t; w = [100 * e["hp"] / e["max_hp"] for u, h, e in T if t <= u <= t + 7000 and u <= fd and e.get("max_hp")]
                if t <= fd: out.append(round(min(w)))
        return out
    B, V = lows((1234681, 1235125)), lows((1234734,))
    S[lv].append(dict(res=res, s=(b - a) / 1000, dead=len(dead), low=low[0], clean=not dead, B=B, V=V))
    print(f"+{lv} {sfx} {res:5} {(b - a) / 1000:5.0f} s deaths {len(dead)}", f"first {dead[0][1]} at {(fd - a) / 1000:.0f} s by {dead[0][2]}" if dead else "", f"| lowest before {low[0]:.0f} % ({low[2]}, {low[1]} s) | mana k {mana} | a minute", {v: round(n[k] / m, 1) for k, v in NM.items()}, "| healer potion", pot, "| bellows", B, "volleys", V)
for lv in sorted(S, reverse=True):
    v = S[lv]; k = [x for x in v if x["res"] == "kill"]
    print(f"+{lv}: pulls {len(v)}, kills {len(k)}, kills with no death {sum(x['clean'] for x in k)}, deaths {sum(x['dead'] for x in v)}, kill time {min(x['s'] for x in k):.0f}-{max(x['s'] for x in k):.0f} s median {st.median(x['s'] for x in k):.0f},"
          f" lowest health of a killing pull before a death: median {st.median(x['low'] for x in k):.0f} %, {sorted(round(x['low']) for x in k)}")
    for w, l in (("B", "bellow"), ("V", "volley")): print("   ", l, "median lowest by turn", [round(st.median(x[w][j] for x in v if len(x[w]) > j)) for j in range(7) if any(len(x[w]) > j for x in v)], "at 10 % or less", [sum(1 for x in v if len(x[w]) > j and x[w][j] <= 10) for j in range(7)])
