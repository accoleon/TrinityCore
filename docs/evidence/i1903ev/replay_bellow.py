#!/usr/bin/env python3
"""The second Ravenous Bellow of our pulls, members alive at its first hit: recorded health, hits and heals, then the hits scaled to the
health lost that i1903eb expects of the merged tree (its README: Restoration 515k of 1063k, Arms 350k of 1067k, Feral 270k of 1088k,
Outlaw 250k of 962k, Brewmaster 120k of 219k), with and without the member's own defensive.  usage: replay_bellow.py DB:RUNS"""
import collections, json, sys
import hoardlib as h
con, runs = h.connect(sys.argv[1]); BEL = 1234681
KEEP = {"Resto": 515 / 1063, "Arms": 350 / 1067, "Feral": 270 / 1088, "Outlaw": 250 / 962, "Brew": 120 / 219}
# Without the row that needs a ready defensive (the "health lost now" column): Survival Instincts, Defensive Stance or Feint missing.
BARE = {"Resto": 515 / 1063, "Arms": 580 / 1067, "Feral": 670 / 1088, "Outlaw": 600 / 962, "Brew": 120 / 219}
tot = collections.Counter()
for p in h.pulls(con, runs):
    line = []
    for g, s in p["members"].items():
        own = h.rows(con, g, p["start"], p["start"] + 66000, ["Combat.damage.taken"])
        big = [t for t, *_, d in own if d["spell"] == BEL and t > p["start"] + 44000]
        if not big: continue
        t0 = big[0]
        heal = [(t, json.loads(x)["effective"]) for t, x in con.execute("select t, payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.target_guid')=? and json_extract(payload,'$.effective')>0", (t0, t0 + 11000, f"Player-1-{g:08X}"))]
        win = [(t, d) for t, *_, d in own if t0 <= t <= t0 + 11000]
        d0 = win[0][1]; mx = d0["max_hp"]; start = min(mx, d0["hp"] + d0["health_removed"])
        def die(keep, hp):
            low = hp
            for t, v in sorted([(t, -(d["health_removed"] * (keep if d["spell"] == BEL else 1))) for t, d in win] + heal):
                hp = min(mx, hp + v); low = min(low, hp)
                if hp <= 0: return 0.0
            return low / mx
        a, b, c = die(1, start), die(KEEP[s], start), die(BARE[s], start)
        tot[s, "n"] += 1; tot[s, "recorded"] += a <= 0; tot[s, "merged"] += b <= 0; tot[s, "merged, no own defensive"] += c <= 0
        line.append(f"{s} {start/mx:.0%}->{a:.0%}/{b:.0%}/{c:.0%}")
    print(p["id"], "; ".join(line))
print("deaths at the second bellow, by specialization:")
for s in KEEP: print(f"  {s:7s}", {k: tot[s, k] for k in ("n", "recorded", "merged", "merged, no own defensive")})
