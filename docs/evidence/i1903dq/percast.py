#!/usr/bin/env python3
"""Effective and raw healing per cast of the healer's direct heals, by how many members are hurt at the cast.

Usage: percast.py DB[:RUN,..] ...   (window as healsplit.py; the reference 0-270 s)
A cast's hits are the healer's non-periodic heal events of its spell within 3 s after the cast start and before the next cast of
the same spell. `under 50`: a living member is under 50 percent at the cast."""
import bisect, statistics, sys
from collections import defaultdict
import healsplit as H
m = H.m; IDS = {1064: {1064}, 77472: {77472}, 61295: {61295}, 73685: {73685}}
A = defaultdict(list)
def feed(side, casts, hits, hp, members):
    keys = {k: [x[0] for x in v] for k, v in hp.items()}
    def at(k, t):
        i = bisect.bisect_right(keys.get(k, []), t) - 1
        return hp[k][i][1] if i >= 0 else 100
    for sp, ids in IDS.items():
        cs = sorted(c[0] for c in casts if c[3] == sp); hs = sorted(x for x in hits if x[1] in ids)
        for i, t in enumerate(cs):
            e = min(t + 3, cs[i + 1] + 0.4 if i + 1 < len(cs) else 9e9)
            w = [x for x in hs if t + (0.45 if i and t - cs[i - 1] < 1.8 else 0) <= x[0] < e]
            v = [at(k, t) for k in members]; v = [x for x in v if x > 0]
            n = sum(x < 80 for x in v); b = "0" if n == 0 else "1" if n == 1 else "2+"
            for lab in [b] + (["under 50"] if v and min(v) < 50 else []):
                A[(side, sp, lab)].append((sum(x[2] for x in w), sum(x[3] for x in w), len(w), max([x[3] for x in w] or [0])))
cap = {}
def measure(t0, t1, hp, dead, combat, taken, heals, casts, pos, healer, members):
    cap["x"] = (hp, casts, members); return defaultdict(float)
H.measure = measure
for a in sys.argv[1:]:
    for p in m.Ours(a).parties(24):
        H.ours(p); hp, casts, members = cap["x"]; h = p.by_role("healer")[0]
        hits = [((t - p.start) / 1000, d["spell"], d.get("effective") or 0, d.get("amount") or 0) for t, _, d in p.db.rows([h], "heal", "done", p.start, p.last, p.run) if not d.get("periodic")]
        feed("ours", casts, hits, hp, members)
H.reference(); hp, casts, members = cap["x"]
ref = m.resolve_ref("26582959", m.WclCache(m.runtime_root() / "cache/warcraftlogs")); h = ref.by_role("healer")[0]
hits = [(ref.fs(e["timestamp"]), e["abilityGameID"], e.get("amount", 0), e.get("amount", 0) + e.get("overheal", 0) + e.get("absorbed", 0)) for e in ref.events("Healing", "Friendlies", 0, 270) if e.get("sourceID") == h and e["type"] == "heal" and not e.get("tick")]
feed("ref", casts, hits, hp, members)
print("| spell | members under 80 | side | casts | effective k a cast (mean) | raw k a cast (mean) | hits a cast | largest hit raw k (median) |\n|---|---|---|---|---|---|---|---|")
for sp in IDS:
    for lab in ("0", "1", "2+", "under 50"):
        for side in ("ref", "ours"):
            v = A.get((side, sp, lab))
            if v: print(f"| {sp} | {lab} | {side} | {len(v)} | {statistics.mean(x[0] for x in v)/1e3:.0f} | {statistics.mean(x[1] for x in v)/1e3:.0f} | {statistics.mean(x[2] for x in v):.1f} | {statistics.median(x[3] for x in v)/1e3:.0f} |")
