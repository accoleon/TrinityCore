#!/usr/bin/env python3
"""Per roster (bot name suffix) on The Twin Fangs: damage by twin, the share of twin damage from hits whose spell
landed on both twins within 1 s (a cleave or spread volley), and where each bot stood (median distance to each twin's
centre and to their midpoint).

usage: twin_split.py <bots-events.sqlite> <suffix> [<suffix> ...]
The window is the roster's first to last damage on a twin.
"""
import json
import math
import sqlite3
import statistics
import sys
from collections import defaultdict

VEX, ITH = 257361, 257368
POS = {VEX: (691.6, -16.2), ITH: (691.3, 15.9)}
MID = (691.45, -0.15)


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    for suffix in sys.argv[2:]:
        rows = db.execute(
            "SELECT e.t, b.name, e.x, e.y, e.payload FROM event e JOIN bot b ON b.guid = e.guid "
            "WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='done' AND e.map=3004 AND b.name LIKE ? "
            "ORDER BY e.t", (f"%{suffix}",)).fetchall()
        twin = [r for r in rows if json.loads(r[4]).get("target_entry") in (VEX, ITH)]
        if not twin:
            print(f"{suffix}: no twin damage")
            continue
        t0, t1 = twin[0][0], twin[-1][0]
        per = defaultdict(lambda: defaultdict(int))
        dist = defaultdict(lambda: {VEX: [], ITH: [], "mid": []})
        hits = defaultdict(list)  # (bot, spell, source) -> [(t, entry, amount)]
        other = defaultdict(int)
        for t, name, x, y, payload in rows:
            if t < t0 or t > t1:
                continue
            p = json.loads(payload)
            entry = p.get("target_entry")
            amt = p.get("amount", 0)
            if entry in (VEX, ITH):
                per[name][entry] += amt
                hits[(name, p.get("spell"), p.get("source_entry", 0))].append((t, entry, amt))
            else:
                other[p.get("target", "?")] += amt
            if x is not None and entry in (VEX, ITH):
                for k in (VEX, ITH):
                    dist[name][k].append(math.hypot(x - POS[k][0], y - POS[k][1]))
                dist[name]["mid"].append(math.hypot(x - MID[0], y - MID[1]))
        both = defaultdict(int)
        spell_both = defaultdict(lambda: [0, 0])
        for (name, spell, src), hs in hits.items():
            for i, (t, entry, amt) in enumerate(hs):
                partner = ITH if entry == VEX else VEX
                j = i - 1
                hit_both = False
                while j >= 0 and t - hs[j][0] <= 1000:
                    if hs[j][1] == partner:
                        hit_both = True
                        break
                    j -= 1
                j = i + 1
                while not hit_both and j < len(hs) and hs[j][0] - t <= 1000:
                    if hs[j][1] == partner:
                        hit_both = True
                    j += 1
                if hit_both:
                    both[name] += amt
                spell_both[spell][0] += amt
                spell_both[spell][1] += amt if hit_both else 0
        dur = (t1 - t0) / 1000.0
        tv = sum(v[VEX] for v in per.values())
        ti = sum(v[ITH] for v in per.values())
        tb = sum(both.values())
        print(f"== roster {suffix}: twin damage window {dur:.1f} s; Vexhul {tv/1e6:.1f} M, Ithraz {ti/1e6:.1f} M; "
              f"share of twin damage on spells landing on both twins within 1 s: {tb/(tv+ti):.2f}")
        print("   other targets in the window: " + ", ".join(f"{k} {v/1e6:.1f} M" for k, v in sorted(other.items(), key=lambda kv: -kv[1])))
        print(f"   {'bot':16} {'Vexhul M':>8} {'Ithraz M':>8} {'both%':>6} {'d_vex':>6} {'d_ith':>6} {'d_mid':>6}")
        for name in sorted(per, key=lambda n: -(per[n][VEX] + per[n][ITH])):
            tot = per[name][VEX] + per[name][ITH]
            d = dist[name]
            med = lambda xs: statistics.median(xs) if xs else float("nan")
            print(f"   {name:16} {per[name][VEX]/1e6:8.1f} {per[name][ITH]/1e6:8.1f} {100*both[name]/tot:6.0f} "
                  f"{med(d[VEX]):6.1f} {med(d[ITH]):6.1f} {med(d['mid']):6.1f}")


if __name__ == "__main__":
    main()
