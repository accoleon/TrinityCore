# The party stays with its tank: 14 keys of Den of Nalorakk to second 700

Wave: build `f82498a9fda1`, 14 parties at once from the entrance (`set.stage`): keys 1-6 log 24460440 +20, 7, 8, 10 route blood +21, 9 and 14
log 23351536 +20, 11-13 log 23320902 +20. `AllowTwoSide.Interaction.Group = 1`. All bots as staged. Archive: `RAW-WINDOWS.md`.

**Result: fail.** One wipe inside the window, 10 of 14 keys without a death from the second gather on (12 asked), 13 stretches of a dealer
beyond the logged distance.

| check | result | table |
|---|---|---|
| no wipe to second 700 | fail: key 9 at 153-209 s. Keys 1 (709 s) and 4 (from 685 s, last at 728 s) wipe in a fight begun before 700 s | `deaths-wave.txt` |
| 12 of 14 without a death from the second gather on | fail: 10 (deaths in 1, 4, 9, 11). First gather, counted apart: key 3, Brewmaster, 112.0 s | `deaths-wave.txt`, `deaths-by-second.txt` |
| nobody beyond the logged distance over 4 s (healer 111 yd, dealer 96 yd: the farthest member of the logs of the routes played) | healer pass in 14 keys; dealers fail: 13 stretches in keys 2, 3, 4, 5, 6, 8 | `check-wave.txt`, `logged-apart.txt` |
| a crossing ends within 0.5 s of its aura | not shown: no crossing in the window | `check-wave.txt` |
| no patrol joins while the tank waits | pass: 0 joins, 7 steps aside. In key 9 the patrol 11000565 joined a waiting member while the tank drew (112.8 s) | `check-wave.txt` |

`check.py` counts a join when the tank was out of combat and moved under 4 yd in the seconds before; that rule is this set's own.

## The three observables

1. **Second gather of 24460440, i1903sd keys 11 and 12.** The next points of the tank's trail lay in the reach of the standing 11000551. The way
   lane led the member back to such a point and held it; each release started the wait anew, so its limit was never reached (32 `walked_end`
   rows in key 12). Corrected: the member goes on to the first trail point past the reach (`BotWayRules::PastReach`), and the waits add up. The whole
   keys of i1903rs do not show that hold, so it needs the staged start; this wave has 3 `past` rows, 2 `walked_end` and no `gave_up`,
   and does not prove the correction. After it, the healer of key 12 stood from 49.7 to 160 s: `BotCarryOrders::WaypointRound` answered `hold`
   for the follow walk, 18 yd inside the reach of 11000567. Not corrected.
2. **Crossing of i1903rz key za.** The dispel's aura had not ended: 1239860 stayed on the Warrior from 867.60 s to its death at 874.60 s.
   What ended was the bar 1309951 (868.17 s), and the healer had spent its cure on itself (867.88 s). The walk went on to its time limit
   without a cure to come. Corrected in `BotDispelPlanner::PlanCrossings`; covered by a unit test only.
3. **The waiting tank on a patrol's walk.** The proposal 05fdaaa8aa44..38abb09217e is right and applied, and played here.

## What still splits the party

All 13 stretches are gate errands or the way back from one (`far-stretches.txt`):

- `BotGateOrders::ShareErrands` (`BotGateOrders.cpp:781`) sets `leads` when a pack is carried into the gate's boss. Line 1034 then asks no detour
  bound and line 849 turns nobody back, although the tank is only drawing that pack: key 3 gives an errand with 83 yd of detour 0.15 s after the
  draw, keys 4, 5 and 6 with 138 to 204 yd.
- With `leads` false the bound compares the detour to the rally point only, not how far the member is behind: key 4 gives errands to two members
  107 and 120 yd behind the tank (detour 14 and 13 yd).

- The way back adds to it: in key 6 Subtlety had used its spawn at 232.0 s, and the way lane led it back from the patrol 11000565 and held it from
  235 to 249 s, while the tank went on to the next gather. The correction of the waits covers standing creatures, not patrols.

Proposed, not written: the bound of a drawn gather holds for a carried pack until the tank stands with it, and an errand asks the distance to the
puller for every member. It needs its own build and wave: the gate's uses must still be done before the boss.

## Deaths outside the three changes

- Key 9: two Spirits of Hunger, three Keen-Eyed Strikers and a Matriarch at once after the patrol joined.
- Key 1: Subtlety's area spell 1310209 (12 yd) hit Matriarch 12195009 of a standing pack at 686.49 s; 6 creatures joined 12 (`area-hit-key1.txt`).
- Key 4: Demonology by 1241214 of an Earthwhisper Tender (501352) at 684.8 s. In the pull after the first boss of the six 24460440 keys no
  creature dies between second 44 and second 110 of the fight; keys 1 and 4 wipe in it (`pull-after-first-boss.txt`).
- Key 11: Arcane by 1235125 of The Hoardmonger, Ice Block ready. Key 3: the Brewmaster by its own Stagger (124255).
