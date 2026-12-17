# i1777i: raid finder Nek'zali 3470, the second Echo of Jawae's spawn and wake

Slice i1777i. Before: bots tip 6012fa0c28; after: 3c0d82cf4c (+ d5f17743fe, the regenerated `bot_boss_event_cast` SQL).
Staging: `docs/reference/wcl/3470-raid-finder-nekzali.stage` as five raids in one stage file (`batch.py`, every bot renamed
`<name><b|c><a-e>`), one `./stack.sh stage` call per wave on the same stack: `nekzali-batch-b.stage` before, `nekzali-batch-c.stage`
after (125 bots each; the before wave was logged out with `park-b.stage` before the rebuild). Slice bots.conf: Bot.Raid.Enabled = 1,
Bot.Stage.SkipFinderItemLevel = 1, Bot.Debug.CombatMetrics = 1, Bot.Debug.SpellHits = 1. No GM line.

## Retail (8 stored raid finder kills, `echo-*.txt` reference rows, `retail-events.txt`)

- Both Echoes come from two 1289902 casts at the same moment (4FPYv9xTKHgcLfrM#2: two `summon` rows at 50.5 s).
- Both tether: Tether of Awakening 1289696 is applied once and loses one stack (`removebuffstack`) at Echo 1's death.
- Echo 2 casts nothing and takes no damage while Echo 1 lives. Its Soul Transfer 1292248 begins 1.0 s after Echo 1 dies in all
  eight kills (80.1->81.1, 118.5->119.5, 101.2->102.2, 113.6->114.6, 89.8->90.8, 107.1->108.1, 109.2->110.2, 79.0->80.0), while
  the gap from the summon varies 30.3-40.7 s: the wake follows the death, not a timer.
- Echo 2's first damage taken comes 1.5-4.2 s after its wake (2.5-5.2 s after Echo 1's death). Echo 1's first damage comes
  0.1-4.3 s after its summon, so an Echo is attackable from its Soul Transfer start; the Echo 2 delay is the players' switch:
  the Balance druid's Sunfire lands on Echo 2 5.0 s (4FPY) and 5.3 s (Qd8P) after the wake.
- BigWigs/DBM (`client/_retail_/Interface/AddOns/BigWigs_TheVenomousAbyss/Nekzali.lua`,
  `DBM-Raids-Midnight/TheVenomousAbyss/NekzalitheSoulcoiler.lua`) have no Echo timer; guide video B: "She activates one of these
  at a time with Soul Transfer"; Method: "Kill both Echoes of Jawae to sever the tethers".

## The script before

`boss_the_venomous_abyss.cpp` EVENT_SOUL_TRANSFER summoned both Echoes attackable (DoZoneInCombat) and woke Echo 2 on a fixed
34.6 s timer (EVENT_SECOND_ECHO). After: Echo 2 gets ACTION_ECHO_DORMANT at its summon (SetImmuneToAll + SetUninteractible, no
DoZoneInCombat, UpdateAI idle) and still tethers; SummonedCreatureDies schedules EVENT_SECOND_ECHO 1 s after Echo 1's death, which
clears the flags, puts it in combat and begins its Soul Transfer (Hungering Pyre 18 s later as before).

## Result (`echo-before.txt`, `echo-after.txt`, `nekzali-*.txt`, `compare.txt`, `telemetry/encounter-N-ref.*`)

| measure | before (1-5) | after (6-10) | reference (8 kills) |
|---|---|---|---|
| Echo 2 summon | with Echo 1 | with Echo 1 | with Echo 1 |
| Echo 2 Soul Transfer after Echo 1's death | 7.5 (6.6-8.6) | 1.0 (1.0-1.0) | 1.0 (1.0-1.0) |
| Echo 2 first damage after Echo 1's death | -15.9 (-22.0 to -14.4) | 1.0 (1.0-1.1) | 3.5 (2.5-5.2) |
| Echo 2 Soul Transfer after the summon | 34.6 | 27.4 (25.9-28.4) | 35.7 (30.3-40.7) |
| Echo 1 lifetime | 26.2 (25.8-27.4) | 26.0 (24.6-27.1) | 34.2 (24.9-39.2) |
| Echo 2 lifetime (first damage to death) | 44.7 (43.2-52.6) | 31.0 (30.0-31.1) | 28.6 (24.0-33.1) |
| Echo 2 death after Echo 1's | 30.2 | 32.0 (31.0-32.1) | 32.5 (26.6-36.7) |
| kill time s | 140.9 (138.1-143.5) | 142.1 (137.2-144.4) | 193.0 (137.0-204.9) |
| deaths | 0 | 0 | - |

Echo 2's first damage after the wake is 0.0-0.1 s (Sunfire 164815, Shadow Word: Pain 589 and 1286970 from bots already in range),
against retail's 1.5-4.2 s. Echo 2's wake 27.4 s after the summon is earlier than retail's 30.3-40.7 s because Echo 1 dies
sooner: the raid deals 12.8 M to Echo 1 in the 11 s before the tether (reference 4.0 M, `nekzali-after.txt`).

`compare.txt` (against the default reference YrXcwT3CxzbGtPQg#1): inside 0.75-1.33 before and outside after are the Soul
Transfer and Hungering Pyre interval (0.92 -> 0.73; the default reference's 37.7 s Echo 1 -> Echo 2 gap against our 26-28 s)
and Hollowing Strikes damage 0.77 -> 0.73 (per pull 0.66-1.08 before, 0.65-0.88 after). Moved into the band: Slithering Flame
0.40 -> 0.78, Melee 0.71 -> 0.75. Hungering Pyre damage 0.69 low -> 1.34 high.
