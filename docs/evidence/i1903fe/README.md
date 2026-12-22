# i1903fe: tank spots for Sentinel of Winter and The Hoardmonger, and the packs carried into the two bosses after The Hoardmonger (item 1903)

Offline run: no party was staged. The changes are checked by build, boot, unit tests and by geometry against the logs; no effect in
a fight is measured. References: the +21 to +25 kills of `docs/reference/mplus/den-of-nalorakk/`.

## Where the references hold Sentinel of Winter 244100 (`walls.py`, `walls.txt`)

The position follows the boss's casts, not its health.

| time in the 63.1 s cycle | +21 to +24 |
|---|---|
| Raging Squall 1235623 (cast at 13 s) | off the north wall: in the south-west in the first cycle, then usually east (+22 (4604,-5190), +23 (4598,-5197), +24 (4600,-5194)) or west |
| Shattering Frostspike 1235783 (cast at 25.2 s) | +22 to +24: at the north wall in 10 of 10, boss (4569..4575,-5181..-5184), 1.7-5.4 yd from the blizzard's edge, tank beside it along the wall. One Shivercore is 0-3.8 yd from the boss, the other 15 yd |
| until Frozen Tempest 1235656 | 5-10 yd south of the wall, between the cores |

+21 stands 7-12 yd off the edge (cores 7.5-15 yd). +25 does not use the wall in any of 4 Frostspikes (both cores 15 yd away) and kills it too.

## `tank_at`

`tank_at BOSS X Y from PCT to PCT [before CAST_SPELL lead MS] | name` in an `encounter` block with `tanks each_boss`. The first line that
holds wins. With a cast it holds from MS before the boss begins the cast until the cast ends; the time is read from the boss script's
EventMap through `bot_boss_event_cast`.

| line for 244100 | tank stands | boss ends, simulated from 4 starts and 3 reaches |
|---|---|---|
| before 1235623 lead 13000 | (4606,-5189) | (4599..4603,-5189..-5194) |
| before 1235783 lead 10000 | (4566,-5182.5) | (4570..4572,-5183..-5185), facing 162-169 deg; one core 15 yd south, one 3.75 yd from the boss (7.5 yd in 1 of 12) |
| otherwise | (4572,-5196.5) | (4571..4572,-5190..-5192), 7-13 yd from both cores |

What changed against f859bcd6d3e, which reused the order that waits at a boss's home:

- it is an order role of its own (`at`): the exemption from front shapes that the home order has does not apply to it;
- the shelter spot, soaks, cover and the hazard escape come first; a spot inside a ground effect is not walked to;
- a rooted boss is not waited for: the tank stays if it is in reach, else it goes to the boss;
- the tank only walks while the boss is on it. A real player is never given the order. No row: nothing changes;
- the `arena` rule lets the tank stand at such a spot past the rim (two of the three are 32 yd from the centre, the radius is 29).

`tanks each_boss` is new for this boss: the tank lane now also gives it the opening taunt.

## The Hoardmonger 241812 (`hoard.py`, `hoard.txt`)

The boss takes the nearest unused pile at 90 and at 70% health; i1903fc measured that the order bone, meat, mushroom hangs on 1.4 and 0.7 yd at the slam
spot (4246.5,-5240.9). Its two spots are in the guide, none under 70%. Checked against this tree:

| | (4253,-5249), 100 to 90% | (4258,-5237), 90 to 70% |
|---|---|---|
| pile taken, margin when the boss has followed the tank to melee reach (5.8 yd by combat reach) | bone, 5.8-15.8 yd; 7.4 from the slam spot | meat, 11.4-17.2 yd |
| the same with 7.6 yd of reach | 2.7-15.7 yd; 5.0 from the slam spot | 8.4-16.1 yd |
| navmesh, 21 yd in 8 directions (Hearty Bellow's knockback) | walkable, level within 1 yd | the same |
| from the slam spot | 10.4 yd | 12.1 yd |

- The margin does not exist while the boss stands at the slam spot itself: if its health crosses 90 or 70% during the slam or the hold after it, the old
  1.5 and 0.6 yd apply. (4256,-5252) would give 11-18 yd at the first pile if the next run shows the spot is too weak.
- Hearty Bellow only follows the Meat Pile, so at the usual order no `tank_at` line is active when it throws.
- The slam 1234021 is a cone of 120 degrees and 50 yd aimed at the tank: no spot is outside it. The tank leaves it by the hazard escape, which comes before the
  spot: 9.0 and 10.5 yd to the side, about 1.5 s of the 4 s cast. It is 5 yd at melee reach. The spot is not walked back to while the cone covers it.
- The boss stands at most 8 yd from the slam spot while it follows from there, so healer and ranged keep their distances to within that.
- Packs carried into the pull follow the tank to the spot; what they do to it there was not computed.

## Route pull 22 (3 Frostfangs, 2 Frigid Maulers) into Sentinel of Winter: not carried

References (`pack.py`, `focus.py`, `tankload.py`): all of +21 to +25 bring it in 8 s before to 4 s after the boss's first hit. It stands 2-7 yd
from the boss and dies to area damage, not to an order: dealers cast at the boss mostly. At +24 the Frostfangs die at 73-76 s, the Maulers at 96-97 s.
It hits only the tank. No reference tank dies; the +24 Brewmaster goes down to 22%.

Projection for our Brewmaster at +24 (`ourtank.py`; damage + absorbed per second, the same sum on both sides):

| | landed on the tank |
|---|---|
| reference +24, boss and packs, first 80 s | 0.73, 0.65, 0.93, 0.41 per 20 s: mean 0.68M/s |
| of it from the boss | 0.20M/s |
| our archives i1903dj wave 5 and i1903dg, 80 s windows at 0.5-0.8M/s | 29 windows, the tank dead in 13 |
| the same at 0-0.2M/s | 209 windows, dead in 3 |

The archives are older than the merged survival rules. Of those, i1903ei raises what lands (creature damage x1.0 for x0.869, about 7 of each 100
more past Stagger), i1903eq's heals return about 5.5 of each 100. Together they do not show that the tank lives, so the pack stays a pull of its own.
The archive windows are from the whole run, many of them at The Hoardmonger or in a gather of the first stretch, so they
measure the load and not this fight; a window that ends in a death is averaged up to the death.
Pack figures of the references include the Terra Rumbler left over from pull 21.

Time given up: about 33-57 s. The pack is 130M; killed alone it takes 46-70 s at our 0.97M/s on one creature times 5^0.4 to 5^0.66, and
carried it slows the boss by about 13 s.

To carry it later: add `into 244100 keys 21` to route pull 22 and apply `carry-from-afar.patch.txt` (with its tests). The patch passes
`git apply --check`; it was never built or tested. It is needed because (a) the pack's pull chain is shared with pull 21, which would gather it early,
(b) the 60 s bound on holding the boss runs from the time the boss can be pulled, long before pull 22, and (c) the walk of about 185 yd is cut at 30 s.
It is left out of the code because route pulls 13 and 14 into The Hoardmonger use the same lane. `carry_kill` has no effect on a boss with
an encounter policy: the target lane adds carried creatures only without one.

## g70 (2 Beasttamers, 2 Saberfangs, 1 Mystic) into Nalorakk: not carried

In +21 to +25 it joins 5 s before to 17 s after the pull; its creatures die between 27 and 197 s and hit only the tank: 107M unmitigated at +24,
nearly as much as Nalorakk's 114M (`nalpack.py`). All five parties cast Shroud of Concealment 114018 about 7-14 s before g71 (`shroud.py`),
not only the +24 party as `../i1903dx/README.md` says. Our route cannot reach the same without a stealth skip: the five creatures stand at (4811..4818,-4862..-4876) and
the guide's walk goes through (4825,-4868), between them. The free width of the causeway beside them was not measured. The order stays g70, g71 + g72, Nanea.

## Files for the root repository

- `compile_dungeon_guide.tank_at.patch.txt`: compiler, grammar README and tests. It also updates three counts of the Den guide that i1903ey's guide
  lines change, so it lands together with the guide diff (146 tests pass with both).
- `den-of-nalorakk.guide.diff`: i1903ey's diff plus the four Sentinel and three Hoardmonger lines. Both pass `git apply --check` on the root repository.

## What it cannot show

- That the boss walks as simulated: a Snowdrift, a Squall impact or a Rimeshatter soak can take the tank off the spot.
- Whether the wall shortens the kill. The +25 party did without it.
- Whether the merged survival rules let the tank live with the pack. A window without a death at 0.7M/s in the next run is the evidence for the carry.

## What a combined party run can check

| number | expected | from |
|---|---|---|
| tank at the wall at Frostspike | `spell` 1235783, `spot_yd` at most 2 in 8 of 10 casts | query below |
| boss at the wall then | `boss_y` above -5187 | same |
| a Shivercore within 8 yd of the boss | 1 of 2 per Frostspike | positions of 244759 |
| the hold in a ground effect | `hazard` true in under 10% of rows | same |
| The Hoardmonger's piles | bone, then meat, in every pull that reaches 70% | `Server.log`, lines `leaps to the ... Pile` |
| tank deaths at Sentinel | 0 | `encounter_death` |

```
sqlite3 bots-events.sqlite "SELECT t, json_extract(payload,'$.spell'), json_extract(payload,'$.spot_yd'), json_extract(payload,'$.boss_x'), json_extract(payload,'$.boss_y'), json_extract(payload,'$.hazard') FROM event WHERE subsystem='Combat' AND feature='encounter' AND type='stand' AND json_extract(payload,'$.kind')='tank_at' ORDER BY t"
tools/telemetry/telemetry <slice> encounters
tools/observe/observe <slice> check docs/evidence/i1903fe/boot.check
```
