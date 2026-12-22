# From The Hoardmonger to Sentinel of Winter at +20 (item 1903)

Base 4f97f733ee9. Two builds, a wave of eight +20 parties each (`den-key20.stage --suffix`, then `after-hoardmonger*.stage`); a party ends
at the Sentinel, at its second wipe or 900 s after its start. **The goal is not met**: two of eight parties reach the Sentinel, in 792 and
856 s (references 402-506 s), and the wipes are not fewer.

| | run 3 | gt wave 1 | gt wave 2 | wave 1 (3acbc6e6884) | wave 2 (6dd0a3dd362) |
|---|---|---|---|---|---|
| parties | 5 | 8 | 8 | 8 | 8 |
| at the Sentinel in 900 s | 0 | 0 | 2 (773, 813 s) | 0 | 2 (792, 856 s) |
| wipes / parties without one | 4 / 1 | 3 / 5 | 4 / 4 | 6 / 2 | 7 / 3 |
| deaths | 45 | 42 | 40 | 60 | 54 |
| Pulverize hits (casts seen) | 50 | 49 | 57 | 38 (48) | 20 (58) |
| hit after leaving and coming back | - | - | - | 13 | 0 |
| parties that woke the Terra Rumblers at shelter 0 | 5 | 7 | 8 | 8 | 0 |
| route pull 20 begun, median s | 333 | 462 | 480 | 394 | 336 |

Wave 1 is not comparable in wipes: the staged parties start without the enemy forces of the first half, and the forces lane
(`Bot.Dungeon.KeystoneForces`) added off-route packs of Glacial Revenants. It was 0 in the slice's conf for wave 2; run 3 and i1903gt's waves had no added pack either.

## Causes, before (`before-*.txt`, 21 parties)

1. **Pulverize 1240280** (15 of the 75 groups of deaths begin with it, 3 more with the Rumblers there): 156 hits of 40-140 % of health and a 4 s stun.
   The references are hit 3 times in 29 casts: all five walk from about 5 to 14 yd in the 4 s. Ours were given an escape spot 2 yd from the caster,
   because the area of the member's own victim was left out of the escape's shapes.
2. **The three Terra Rumblers 12195053-55** (19 groups, 3 of them cause 1's): shelter 0 lies among them, 20 of 21 parties woke them on the way to it.
   No reference fights them or uses that shelter.
3. **The Winter Squall's wind** on members running back alone after a wipe (12 groups, run 3 most): 7 ticks kill.
4. **Cryo Surge 1239860** (4 groups): dispelled in 1.2 s like the references; where the dispel is late the bearer carries it 6-10 s.
5. Time: the references gather route pulls 15-17 in one pack and 18-20 in the next (`ref_packs.txt`) and stand at pull 20 after 150-200 s, ours after 330-480 s.
   The gather size is another lane's work and was not touched.

A wipe on pulls 20 and 21 costs a recovery of about 165 s (i1903gt's table).
Damage taken a fight second against the references: `ref_dps.txt`, end of each `*-parties.txt`. Hit sizes were checked by i1903ee and i1903gj.
Server value fixed: Pulverize begins 3.66-4.07 s after Glacial Tomb in 17 of 17 logged pairs, ours at 3.0 s.

## Changes, one commit each

| change | wave 2 shows |
|---|---|
| the victim's cast area is an escape shape (`BotAIHazard.cpp`) | members leave; 0.34 hits a cast |
| a member stays out until the cast has ended | hits after coming back 13 -> 0 |
| a shelter that draws an idle creature comes last; one that draws a creature the route leaves standing is none (`BotShelterOrders`, `BotShelterPlan`) | Rumblers 0 of 8 parties; wind damage on the others 1.04 -> 1.44 % a fight second, and party wa wiped in a wind (357 s) |
| Pulverize 3.66-4.07 s after the tomb (`den_of_nalorakk.cpp`) | first tomb tick at -1.9 s of the cast |

18 of the 20 hits left are on entombed members (`wave2-pulverize.txt`): the tomb is broken too late.

## What wipes wave 2 now (`wave2-deaths.txt`)

- **wa 792, wd 649, wg 643 s, and wf's deaths at 457 s**: on the way from shelter 4 to route pull 21 the tank walks through (4501, -5490) and wakes the
  Glacial Revenants 12195067-68 and the Terra Rumbler 12195066. The approach finds the straight way and both sides blocked by Revenants, holds
  4.6 s and goes straight (`blocked_straight`, `BotPullApproachOrders.cpp`). Three Revenants' Cryo Surges then outrun one dispel.
  The references pass 14-22 yd from the patrol 12195069-70 to the west.
- wh 330 s: Cryo Surge on two members side by side at pull 20. we 395 s: Pulverize on entombed members, then the tank. wd 146 s: Territorial Matriarch, pull 16.
- 6 parties lost members alone in the wind on the run back (wa 501, wd 773, we 482, wf 622, wg 762, wh 455 s): the cycle starts when the first member enters the
  empty area, so that member always meets the wind 4 s later.

## The next party run

Must show: no Terra Rumbler 12195053-55 engaged, Pulverize hits only on entombed members, no member within 13.5 yd at the end of the cast.
Take back: the shelter rule (the two shelter commits) when parties wipe in a wind on route pulls 19-20 with no shelter given
(`Dungeon.shelter.target` result `none`); the stay-out rule when melee members stand out of a boss's cast area that a reference stays in.

## Files

`before-*`: the 21 earlier parties; `wave1-*`, `wave2-*`: parties, deaths with their last hits, each Pulverize hit, tombs; `ref_*.txt`: the
references +19, +21 to +25; `near_spawn.txt`: the nearest a reference came to each spawn; `readers/`: the scripts (`common.py` names the databases).
