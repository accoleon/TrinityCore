# Nalorakk's Echoes, the last Glacial Tombs, and a dispel that keeps being refused

Wave: 8 whole keys of route `blood` at +20 and 4 parties started before the last gather ahead of Nalorakk (`set.stage`), build 9d4aa3f598ab, run 3 of the archive.
Before: the 11 keys of `i1903pb`, run 2. Set report: `report.md`. Readers in `readers/`, their output in `tables/` (`*-before.txt`: the same reader on `i1903pb`).

| check | before | wave | |
|---|---|---|---|
| Spectral Slash 1255577 at Nalorakk, strikes / ticks | 24 / 57, one key 23 / 54 | 0 / 0 in 12 fights | met |
| on one member twice within 3 s | 12 | 0 | met |
| deaths at Nalorakk | 6 | 0 | met |
| deaths by Pulverize 1240280 in a Glacial Tomb | 2 | 0 | met |
| `blood` keys in time | 7 of 8 | 7 of 8 (`complete.txt`): `are` 32.5 s over, with 30 s of penalties | **not met** |

`are` counts for all fights here: `mplus-run` closed the set before its end, the server ran on (`Server-are.log.zst`).

## Nalorakk (`barriers.txt`, `drops.txt`)
Spectral Slash is a stack of 12 s that ticks every 2 s: the rhythm of 2 s is the aura's, not a member walking into an Echo each time. The script agrees with the one strike in eight logged runs; not changed.

| | logs | before | wave |
|---|---|---|---|
| walk from the mark to the drop, yd, median | 16.4 | 10.8 | 17.8 |
| nearest Echo to the party's place at an Onslaught, yd, p10 / median | 15.7 / 20.2 | 4.2 / 8.0 | 19.5 / 21.2 |
| Onslaughts with one under 8 yd | | 32 of 66 | 0 of 72 |

Cause: the drop plan kept clear of where the boss stands next, not of the guide's later places. In the failing fight Zul'jarra landed with Echoes 4.2, 5.0 and 6.2 yd away. The covered spot chosen there lay
0.5 yd off a touch, the escape leaves at 1 yd: cover and escape sent four members to and fro through the Echoes. No part of the change of `i1903pb` was seen in it.
The second half (a covered spot off every touch, no yield to the escape beside one) had no occasion in the wave: proven by unit tests only. A cover enclosed by Echoes on every side would still be crossed.

## Glacial Tomb (key aql of `i1903pb`, 982.6 to 990.35 s)
The tank's and the healer's Tombs rank first; the Rogue's and the Elemental's broke 0.25 s before Pulverize. What was still ready:
- The Warrior, free from 982.7 s, left the strike at 986.35 s with 4.0 s on its cast: its ordered Tomb was 8 yd away, and only one in melee reach let it stay. No damage of it on the last two Tombs after 986.8 s.
- Blessing of Freedom was ordered on the Rogue at 989.15 s and cast at 990.08 s: the Paladin finished a Holy Light first.
- The Rogue's Feint was ordered for the strike and pressed 3 s earlier by its own row (983.94 s): not changed, see below.

Fixed: the first two. Neither had a clear occasion in the wave (one stay after a walk, of 0.5 yd): unit tests only. Time held is unchanged (`tombs.txt`, median 1.27 -> 1.33 s); members still held as Pulverize landed 2 -> 0.

## Dispel (`ahead.txt`, `busy.txt`)
The Priest was busy with timed heals on the falling tank (`blow_heal` `tank_first`), which took each global cooldown after Purify was ordered; the order timed out as `busy`. Each plan moved an open order's expected time on.

| healers' orders for an aura that takes all health | before, 11 keys | before, 8 `blood` | wave, 8 `blood` |
|---|---|---|---|
| timed heals cast ahead of one | 5 | 1 | 0 |
| refused `busy` | 13 of 206 | 8 of 143 | 4 of 140 |
| ticks on neighbours later than 1.5 s, auras | 47, 135 | 21, 87 | 17, 97 |

The failing case came on 23320902, which this wave did not play. Left: a Blessing of Freedom ordered at the same time takes the global cooldown (2 of the 4 refusals), and an order that the gate `interference` holds
(healer and bearer on two sides of the snow cloud) times out as `busy` instead of being refused.

## Deaths
| key | s | member | cause |
|---|---|---|---|
| ara | 152.4 | Warrior | Feast of Misery 1238725, from several creatures at once |
| ara | 1117.5 | Paladin | Sentinel: Divine Shield for its circle refused five times in a running global cooldown, then Raging Squall 1235641 |
| arb | 533.9 | Warrior | Heroic Leap to its target 27 yd from the tank: three melee hits of the pack |
| arc | 1297.7 | Warrior, Rogue | Poison Spear Volley 1247030; the Warrior had left it and walked back 1.5 s before it landed |
| are | 247.7 | Warrior | Hoardmonger: a Heroic Leap and two Charges took it into the water, `walk_hold` kept it there for 16 s in Ravenous Bellow 1234681 |
| are | 1283.6 | Paladin | Sentinel: Frozen Tempest 1235658, then Rime Detonation 1263597 |
| arg | 1405.7 | Warrior | Primal Echo 1246957 and Arc Lightning 1297778 in 1.5 s |
| arh | 1367.7 | Warrior | the same in 0.4 s |

`are` lost its time at the Hoardmonger (272 s, 188 to 220 s in the others) and on the ridge (788 to 1033 s without a gather, 711 to 896 s in `arf`). Its waits for patrols there come to 8 s; the rest of the ridge is open.

## Checks
Unit tests: 1620 cases passed, new objects (`unit-tests.txt`). `tidy gate` from 983d364375d9: 0 new. `wow-sql-migration check`: ok, no SQL changed. Four fights of the late parties agree with the eight of whole keys.
One late party's tank had another weapon enchantment than logged (`Zodrelatc`).
