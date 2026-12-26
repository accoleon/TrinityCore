"""uses.py ARCHIVE [SERVER_LOG]: every gathering use of every key: when it was clicked and when it ended (gate.use, gate.use_end, gate.broken_off), whether it counted,
the member's yards to its tank and the trips not taken; then per key the offerings counted and the boss, and with the log the script's own count lines."""
from common import *
import statistics as S, collections
G = {245698: "pool", 245638: "pool", 245750: "bush", 244941: "bush", 245716: "barrel"}
L = collections.defaultdict(list)
for k, (label, run, inst, start, end) in sorted(KEYS.items(), key=lambda x: x[1][0]):
    try: boss = boss_at(k)
    except Exception: boss = None
    ends = [(t, g, p) for t, g, p in rows(k, "gate", "use_end")] + [(t, g, dict(p, result="broken_off")) for t, g, p in rows(k, "gate", "broken_off")]
    out = []
    for t, g, p in rows(k, "gate", "use"):
        if p.get("result") != "used" or p.get("use_entry") not in G: continue
        e = min(((u, q) for u, h, q in ends if h == g and u >= t and q.get("spawn") == p.get("spawn")), key=lambda x: x[0], default=None)
        kind = G[p["use_entry"]]
        out.append(f"{sec(k, t):.0f} {SPEC.get(MEMBERS[g][2], '?')[:6]} {kind}{p['spawn'] % 1000} " + (f"{e[1]['result']} {(e[0] - t) / 1000:.1f}s" if e else "no end"))
        if e: L[kind, e[1]["result"]].append((e[0] - t) / 1000)
    print(f"{label} {ROUTE[k]} boss {sec(k, boss) if boss else 0:.0f}: " + "; ".join(out))
for a, v in sorted(L.items()): print(a, len(v), f"median {S.median(v):.1f} s, {min(v):.1f}-{max(v):.1f}")
