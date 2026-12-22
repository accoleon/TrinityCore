#!/usr/bin/env python3
"""The Winter Squall's ring and Sheltered in the reference logs: ref_ring.py WINDS_DIR (the unpacked winds.tar.zst of docs/evidence/i1903dv/RAW-WINDOWS.md)"""
import collections, glob, json, statistics as st, sys
SHELTERED, WINDS, RING = 1233904, 1252825, 1309964
lengths = []; overlap = []; ratio = []; stays = []
for f in sorted(glob.glob(sys.argv[1] + "/*.json")):
    ev = json.load(open(f))["kills"][0]["events"]; on = {}; iv = collections.defaultdict(list); hit = collections.defaultdict(list)
    for e in ev:
        k = (e["ability"], e["target"])
        if e["type"].startswith("apply"): on.setdefault(k, e["t_s"])
        elif e["type"].startswith("remove") and k in on: iv[k].append((on.pop(k), e["t_s"]))
        elif e["type"] == "damage" and e.get("unmitigatedAmount"): hit[k].append(e["unmitigatedAmount"])
    for (a, p), v in iv.items():
        if a == SHELTERED:
            lengths += [t - s for s, t in v]
            overlap += [min(t, y) - max(s, x) for s, t in v for x, y in iv.get((WINDS, p), []) if min(t, y) > max(s, x)]
    print(f.split("/")[-1])
    # Per second and player, before mitigation: Harsh Winds ticks every 1 s, the ring every 2 s.
    per = {a: [st.median(v) / s for (b, p), v in hit.items() if b == a] for a, s in ((WINDS, 1), (RING, 2))}
    for a, n in ((WINDS, "Harsh Winds"), (RING, "ring")):
        print("  %-11s unmitigated per second, median of the players: %s" % (n, round(st.median(per[a])) if per[a] else "no hit"))
    if per[WINDS]: ratio.append(st.median(per[RING]) / st.median(per[WINDS])); print("  ring / Harsh Winds %.2f" % ratio[-1])
    for p in sorted(p for a, p in iv if a == RING):
        v = iv[(RING, p)]; s = sum(t - x for x, t in v); stays.append(s)
        print("  %-22s in the ring %5.1f s of %.1f, %d stay(s): %s" % (p, s, max(t for (a, _), w in iv.items() if a == RING for _, t in w) - min(x for (a, _), w in iv.items() if a == RING for x, _ in w), len(v), [(round(x, 1), round(t, 1)) for x, t in v]))
print("ring / Harsh Winds, per run:", [round(r, 2) for r in ratio], "median %.2f" % st.median(ratio))
print("time in the ring per player: median %.1f s, %.1f-%.1f" % (st.median(stays), min(stays), max(stays)))
print("Sheltered: %d stays, %d shorter than 2 s, %d shorter than 3 s; shortest %.2f s" % (len(lengths), sum(x < 2 for x in lengths), sum(x < 3 for x in lengths), min(lengths)))
print("Sheltered and Harsh Winds on one player at the same time: %d times, longest %.2f s" % (len(overlap), max(overlap)))
