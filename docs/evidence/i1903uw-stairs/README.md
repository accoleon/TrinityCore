# Den of Nalorakk, route `blood` at +21: the deaths on the stairs, and Loa Speaker Nanea counted as a fight ahead

Wave: 14 parties of `set.stage` on commit 6984ac98f8c, from the end of Sentinel of Winter to Nalorakk's death, each with the cooldowns one whole key of i1903uj had left at that second.
Raw data: `RAW-WINDOWS.md`. **Result: fail**, on two points of the check.

| check | asked | wave | |
|---|---|---|---|
| deaths on the stairs | 0 in 14 of 14 | 0 in 14 of 14 | pass |
| wipes | 0 | 0 | pass |
| parties without a death to the end | 13 of 14 | 12 of 14 | **fail** |
| stairs, first blow to the next stand, median | 96 s or less | 74.1 s (fight alone 58.7) | pass |
| plan cooldowns spent less than their recovery before Nalorakk | 0 | 0 | pass |
| presses of his first window | 0.9 | 245 of 252, 0.97 | pass |
| Nalorakk, median | 200 s or less | 200.6 s (194.9 to 216.9) | **fail** |

## The stairs deaths of i1903uj: the server stood still

The 15 death rows on the stairs and the causeway (14 deaths, one member has two rows) are not explained by what a whole key brings.

- Between seconds 1240 and 1300 of that wave the server's updates took up to 3.4 s, in all 14 parties at once; no other second of the wave has a gap of 1 s
  (`tables/stall-parties-uj.txt`). All 15 rows lie in it, each with an update of 2.3 to 3.4 s in the 6 s before (`tables/death-updates.txt`). The other seven deaths have none.
- In one such update a member takes everything that fell due: up to ten strikes of Searing Magma, or three of Primal Echo. Poison Spear Volley strikes 3 s after its cast begins, so the
  walk out of it has no update left.
- Every one of the 10 Volley hits in five waves (i1903uj, ue, uh, tl, tx) has such an update before it (`tables/death-updates.txt`). In the logs Volley strikes nobody (`tables/stairs-logs.txt`).
- Whole +21 keys without a stall there: 29 (i1903ue 8, uh 7, tl 14), no death in the stairs fight (`tables/stairs-*.txt`).
- Health was full in 12 of the 14 keys at the pull (76 and 91 % for the tank in the others), the healer's mana 99 to 100 % in all (`tables/stage-state.txt`).
- Cause of the stall: the host. Its load rose from 68 to 97, a dungeon map's update took up to 3.4 s, and the bots' own update cost 0.34 ms a call after 0.16 to 0.19. Which process took the
  processor or the memory is not recorded; other slices' builders and servers ran with 5 to 7 GB swapped out.

No rule was written against these strikes: nothing in the logs or in the keys without a stall asks for one.
Not covered by this: the +20 parties of route log-23320902 in i1903uh; their party `ya` died on the causeway without a stall.

## The stairs in the logs (`tables/stairs-logs.txt`)

Most logs fight the stairs and the causeway as one or without a gap, so the times there are of both. Each Warbringer casts Primal Echo every 23 s and the Volley 5 to 6 s later; neither is
interrupted. Interrupts go to Lightning Bolt and Arc Lightning. Share of maximum health a hit, median / 90th percentile: Primal Echo 14 / 46, Searing Magma 14 / 18, Shoot 10 / 44.
The Rogues press Feint at most Primal Echoes (read off the table, not counted). The stairs have one Warbringer (vehicle and rider, two rows), the causeway two.

## Loa Speaker Nanea

`BotLustOrders::PullsAhead` now asks `BotLustSchedule::StillAhead`: a creature that is friendly on a pull the run has reached is no fight ahead. Friendly on a pull not reached yet it stays one.
After a wipe in her trial she is hostile again (`Reset`) and counts.

- The row `cast`, next pull 34, 13 to 14 s before Nalorakk is gone in 14 of 14 (`tables/check-uw.txt`, `check-uj.txt`): `hold` for him stands from 66 to 83 s before to his first blow.
- Who reads the list: the raid haste, the potions, the major cooldowns outside the plan (`BurstLater`), the plan's window times (`BotBurstOrders::ReadAhead`), the pace. The defensives do not read it.
- Presses on the pack less than their recovery before him: 86 in i1903tl, 1 in i1903uj (`tables/spent-*.txt`), 0 here. **Most of that gain was there before this change**, with the new windows.
- `BotGatherCapacity::Forecast` skips pulls by place and `BotForcesOrders` friendly creatures; both needed no change.

## Deaths of the wave (`tables/deaths-full.txt`)

| party | second | member | killer | health over 6 s | stood ready |
|---|---|---|---|---|---|
| wc | 367, Nalorakk | Elemental | Nalorakk, Forceful Slam, 111 % of its health in one blow | 100 % throughout | Lay on Hands; Astral Shift had 81 s left, pressed 9 s before; no Forbearance |
| wm | 150, causeway | Holy | Magma Totem, Searing Magma, after four Primal Echoes (742,807) | 100, 94, 96, 99, 46, 40, 25 % | Divine Shield; Divine Protection had 30 s left; no Forbearance |

- **wc**: an update of 1.47 s ended about 0.5 s before the blow; the member began to leave the circle 0.6 s before it. The stage runner's own update took 1434 ms once, when it placed party `wj`, at
  the same second; host load was 17. The staging of later parties into a wave that plays caused it.
- **wm**: no stall (164 ms). At 37 % health the healer gave Blessing of Sacrifice to the Warrior (projected -44 %) and took 47,620 through it; the last blow found it at 12 %. The planner had refused
  for 1.66 s (`caster_falls`) and let go when the healer's own forecast rose above the floor after its Holy Shock; Divine Shield was not pressed at a forecast of 32 % loss. The forecast does not hold
  whom Searing Magma strikes next. Open: it belongs to the valuation i1903si works on.

## Nalorakk

200.6 s against 197.6 s in the seven i1903uj keys with the same windows, read the same way. No cause was looked for; the difference is within the spread of either wave.

## World update

`server info` every 6 s from the first second of the staging, 209 samples: median 1 ms, 95th percentile 26, maximum 307 (`tables/world-update.txt`). Samples miss short stalls: the archive has two
over 1 s, 1573 ms at second 467 (nine parties) and 1166 ms at second 820 (one). Highest host load 71.

## Checks

Unit tests: 1824 cases passed in a fresh directory. Tidy gate: 0 new findings. SQL check: verdict ok. Boot: rev ok, 0 FATAL, 0 Missing name (`tables/tests.txt`, `tidy.txt`, `sql-check.txt`).
