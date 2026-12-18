#!/usr/bin/env python3
"""Per quest accept-to-turn-in time on two sides (Guide.quest.accepted -> the same bot's next Guide.quest.turned_in of the
quest), over each side's newest run_id, for turn-ins inside [from, to).

usage: quest_ratio.py <base_sqlite[,sqlite...]> <after_sqlite[,sqlite...]> <from_epoch_ms> <to_epoch_ms> [min_per_side]
(several databases per side are pooled)
Prints, per quest done at least min_per_side (default 3) times on each side, the median seconds per side and after/base,
then the median of the ratios.
"""
import json, sqlite3, statistics, sys

def durations(path, t0, t1):
    con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    run = con.execute("SELECT max(run_id) FROM event").fetchone()[0]
    rows = con.execute("SELECT guid, t, type, payload FROM event WHERE run_id=? AND subsystem='Guide' AND feature='quest'"
                       " AND type IN ('accepted','turned_in') ORDER BY t", (run,)).fetchall()
    open_at, out = {}, {}
    for guid, t, kind, payload in rows:
        q = json.loads(payload).get("quest")
        if q is None:
            continue
        if kind == "accepted":
            open_at[(guid, q)] = t
        elif (guid, q) in open_at:
            start = open_at.pop((guid, q))
            if t0 <= t < t1:
                out.setdefault(q, []).append((t - start) / 1000.0)
    return out

base, after, t0, t1 = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
need = int(sys.argv[5]) if len(sys.argv) > 5 else 3
def pooled(paths):
    out = {}
    for path in paths.split(","):
        for q, ds in durations(path, t0, t1).items():
            out.setdefault(q, []).extend(ds)
    return out

b, a = pooled(base), pooled(after)
print("quest\tn_base\tn_after\tmedian_s_base\tmedian_s_after\tratio")
ratios = []
for q in sorted(set(b) & set(a)):
    if len(b[q]) >= need and len(a[q]) >= need:
        mb, ma = statistics.median(b[q]), statistics.median(a[q])
        r = ma / mb if mb else float("nan")
        ratios.append(r)
        print(f"{q}\t{len(b[q])}\t{len(a[q])}\t{mb:.1f}\t{ma:.1f}\t{r:.3f}")
print(f"quests={len(ratios)} median_ratio={statistics.median(ratios):.3f}" if ratios else "quests=0")
