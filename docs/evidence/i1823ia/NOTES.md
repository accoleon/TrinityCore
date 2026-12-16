# The Pit of Fangs idle before the Venomfang Infusers

Reproduced with `docs/reference/wcl/3470-raid-finder-nekzali.stage` (finder 3316; `3421-raid-finder-twin-fangs.stage`
with `cleared 3470` stands the raid at the Vexhul kill order's last waypoint, past the ramp). Times are from
Nek'zali's death; `segments.py <bots-events.sqlite> <instance>` prints them (`segments-before-after.txt`).

## The gate

The guide step `walk 547 2.4 467.3 2607 | the floor of the Pit of Fangs` lies inside the Deadly Venom pool
(liquid 1294, spell 1315732, surface z 466.2) that fills the floor at the foot of the ramp from x 543 to 560 across
its width (the step-out positions of every bot). The leader's `dungeon_guide_path` legs end at (547, 2.4, 444.8),
in the liquid, so `BotAI::UpdateLiquidHazard`'s crossing exemption (a spline that ends dry) never applies: the
leader steps out to the west bank, the walk leads it in again, 36 times from +221.5 s to +264.9 s
(`before-leader-liquid-step-outs.txt`), while the raid stands `cohered_idle` (`Group.stuck.stuck` at +240.1 and
+261.1 s: "25 member(s), spread 3 yd ... the party stands together and nothing advances"). No regroup, mana, rest
or pull-safety row is written in the window: it is not a rest.

Fix: the floor point is (540, 3), on the dry west bank; the walk on to (587, 0) ends dry and crosses the pool.

## Before / after (floor arrival = the last Hatchling kill on the floor -> Infuser pull)

| run | instance | floor -> Infuser pull | worst other stall | Twin Fangs kill |
|---|---|---|---|---|
| before | 1 | 43.0 s | 36.8 s (Butei on the Soulcoil Well ledge) | 215.3 s, too slow |
| after, copy a | 2 | 6.2 s | 9.1 s | 199.6 s, in band |
| after, copy b | 3 | 4.0 s | 10.1 s (regroup for Tharmaxb 44 yd back after Gorefang) | 252.1 s, 1 death, too slow |
| after, copy c | 4 | 5.4 s | 5.6 s | 199.7 s, in band |
| reference roster | 5 | - | - | 189.2 s, in band |

## Other stalls seen

- Before, 0-36.8 s after Nek'zali: Butei ended the fight on the sarcophagus ledge (z 530); every drop navlink back
  to the floor (links 32-37) is refused `knee_hit` (BotDungeonMgr navlink hop -> BotWalkValidator, DeliberateDrop
  rays) until link 38 crosses at +29.4 s; `Group.stuck.stuck` stranded/nopath at +24.1 s. Not seen in the three
  after copies.
- After, copy b, +112.1 to +122.2 s: `lead.regroup holding` for Tharmaxb 44 yd back, out of line of sight, standing.
