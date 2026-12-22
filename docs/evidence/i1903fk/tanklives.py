#!/usr/bin/env python3
"""Does our Brewmaster die under a load while its healer lives? Per tank, windows of W seconds of steady fighting that start with the healer alive, cut at the
healer's death: landed damage a second (damage + absorbed, Stagger's ticks left out) against the tank's death inside the window. Usage: tanklives.py W DB..."""
import collections, json, sqlite3, sys
W = float(sys.argv[1]); B = [0, .2, .35, .5, .65, .8, 1.0, 9]; n = collections.Counter(); d = collections.Counter(); low = collections.defaultdict(list); hd = collections.Counter(); why = []
for db in sys.argv[2:]:
    q = sqlite3.connect(f"file:{db}?mode=ro", uri=True); bots = q.execute("select guid, name, class from bot").fetchall()
    heal = {x[1][-2:]: x[0] for x in bots if x[2] == 7}
    for g, name, c in bots:
        if c != 10 or name[-2:] not in heal: continue
        ev = []
        for t, p in q.execute("select t, payload from event where guid=? and subsystem='Combat' and feature='damage' and type='taken' and map=2825 order by t", (g,)):
            x = json.loads(p); ev.append((t / 1000, x["damage"] + x["absorbed"] if x["spell"] != 124255 else 0, x["hp"] / max(1, x["max_hp"]), x.get("source_entry")))
        die = lambda who: [t / 1000 for t, in q.execute("select t from event where guid=? and subsystem='Combat' and feature='death' and type='died' and map=2825 order by t", (who,))]
        td, h = die(g), die(heal[name[-2:]]); i = 0
        while i < len(ev):
            s = ev[i][0]; e = min([s + W] + [t for t in h if s <= t] + [t for t in td if s <= t]); j = i
            while j < len(ev) and ev[j][0] <= e: j += 1
            w = ev[i:j]; tank = any(s <= t <= e + .1 for t in td); healer = any(s <= t <= e + .1 for t in h); span = max(5, e - s)
            if w and (tank or span >= .5 * W) and len({int(x[0] - s) // 5 for x in w}) >= .6 * span / 5:
                r = sum(x[1] for x in w) / span / 1e6; b = max(k for k in range(len(B) - 1) if r >= B[k])
                n[b] += 1; d[b] += tank; hd[b] += healer; low[b].append(min(x[2] for x in w))
                if tank: why.append((round(r, 2), round(span), collections.Counter(x[3] for x in w).most_common(3)))
            i = max(j, i + 1)
print(f"windows of {W:.0f} s that begin with the healer alive")
for b in range(len(B) - 1):
    if n[b]: print(f"  {B[b]:.2f}-{B[b+1]:.2f} M/s landed: {n[b]:4d} windows, tank dead {d[b]:3d}, healer dead first {hd[b]:3d}, lowest health median {100*sorted(low[b])[n[b]//2]:.0f}%")
print("  tank deaths (M/s, s, commonest sources):", sorted(why, key=lambda x: x[0], reverse=True)[:30])
