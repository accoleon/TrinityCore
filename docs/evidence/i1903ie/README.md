# Party run 5 against party run 4: causes, two corrections

Den of Nalorakk. Party run 4 (slice/i1903hf 4326d098ecb) and party run 5 (slice/i1903hr) read again from their telemetry, twelve parties each: `va vb vc` +20 bound 11,
`vd ve vf` +20 on the projection, `wa`-`wf` +24 bound 8. Seconds count from the key's `running` row. Then one wave of six parties (three +20 `ya yb yc`, three +24 `za zb zc`)
on 399c34c711e, `Bot.Dungeon.GatherLearn = 0`, ended after the second gather.

| result in run 5 | cause | branch | verdict |
|---|---|---|---|
| +20 wipe `vb` 333 s | The pull's hold spot lay on the pack itself (every other point crossed by a patrol) and was the members' wait point. The tank stood 139 yd off, its two legs ended `no_way`, the members walked into the Matriarch pack alone; the tank went on to the boss with nobody drawn | older than both runs (`PickHoldSpot`, `ChainStop`) | corrected: wait point. The walk to the boss with an empty pack is open |
| +20 wipe `vd` 200 s | Second gather of 17, 27 creatures met. Healing Tide 169, Spirit Link 88, Rallying Cry 59: none was back | the size: old projection. The later first press (hs) moved Spirit Link past the fight | size replaced by i1903hu, see below |
| +20 wipe `vf` 199 s | Second gather of 17, 22 met. Healing Tide was ready from 188 and `KeptInReserve` refused it to 195.5 at 97-565 % lost, lowest member 8-34 % | hs | corrected |
| +20 wipe `vd` 715 s | Carry of route pulls 13 and 14: the Matriarch pack turned on the Restoration shaman, the tank 23-58 yd ahead without threat | the carry; run 4's `vd` wiped in it too (572 s) | not hs or hn; open |
| +24 route pull 12 dead 560 s against 488 | Fights 497 s against 423 (median), between fights 90 s against 55 (`route-pull-12.txt`). See "The +24 minute" | bound 8, two wait-point or walk deaths | part spread, part bound |
| `wb` Outlaw dead 73 s, Spirit Link ready | `KeptInReserve` (Healing Tide 43 s) and the running Rallying Cry (67 s) both refused it at 240-457 % lost, lowest 19-49 %. The references press at 251-520 % and a second one 2-24 s after the first | hs | corrected |
| Rallying Cry in the first gather 5 against 8 | Seconds with two members at 70 % or less: 43.5 against 37. hs's landed condition stood against 12.5 s of them, most in `we` 4 s and `vf` 3 s; in the other parties the row's own projection or a running cooldown (`rally.txt`) | the row, hs in two parties | spread; hs's landed condition kept |
| third Feast of Misery in 8 of 12 against 5 | first contact to death of the first Spirit of Hunger: +20 53 s against 50, +24 77 against 68, at the same first contact (+24 66 s against 65). The party's damage in that time is 1.78M/s against 2.28M/s at +24, its share on the Spirit 32 % against 27 %: the focus is not worse, the damage is | damage per creature struck | spread at +20; at +24 the damage of the row above. 50 s is not reached by either |
| Berry Bush at +24, 19 s survival at `waits` | the old projection's survival of the eight creatures plus the called one | hr's gate on the old projection | not helped by i1903hu: `waits` again in 3 of 3 +24 parties, now with 95-106 s survival |

## What changed

- `Overwhelmed` (`BotCooldownPlanner`): the party lost 300 % of a member's health in 5 s with a member at 40 % or less. Then the reserve and a running effect
  keep the next group cooldown back for 5 s after the last one, the span the loss is counted over, not 45 s. A deadly window whose order fired is asked again.
  Everything else of i1903hs stands: a cooldown waits for landed damage, and the second is held for 45 s below that loss.
  In the first 300 s of run 5 a healer's cooldown was ready in 29 s of such loss and the reserve held it in 13; in run 4 6 and 4 (`ready-cooldowns.txt`).
- `StopsAtHoldSpot` (`BotPullChainRules`): the members wait at the hold spot when it is 26 yd or more from the nearest undrawn creature of the gather, or no nearer to it than the tank is;
  else at the tank's place. Same cause `wf` 402-422 s (+24, spot 5 yd from the Matriarch, Arms dead, tank 98 yd off).

## The 25 percent rule on run 5's rows (`projection-second.txt`)

Second gather at +20: 17 creatures is 24-44 % at a limit of 25 %, refused in every party but one; 13 (route pulls 10, 11 and 11.1) is 11-17 %, taken. At `vd` and `vf` it is 30 and 31 % for 17, 14 % for 13.
At +24 13 creatures is 16-25 %. The wave took 13 in 5 of 6 parties (`wave.txt`):

| party | second gather | met | chance of the chosen | of the met | result |
|---|---|---|---|---|---|
| ya +20 | 13 | 15 | 15 % | 31 % | wiped 242 s |
| yb +20 | 13 | 15 | 16 % | 32 % | alive |
| yc +20 | 13 | 15 | 15 % | 31 % | Arms dead 219 s |
| za +24 | 13 | 14 | 24 % | 36 % | wiped 316 s |
| zb +24 | 13 | 14 | 22 % | 38 % | wiped 285 s |
| zc +24 | 10 | 11 | 11 % | 16 % | alive |

The first gathers (10 chosen, 9-12 met) had no death. Every party of 13 fought two Spirits of Hunger, each Feast of Misery (1238725) taking 100-700 % of a member's health from the party,
two of them within 1-20 s. **One or two creatures join that the choice does not count; with them the rule itself refuses the gather.** Over the three data sets no gather of a met chance
under 10 % had a death (0 of 16), 10-20 % 2 of 36, 20-30 % 3 of 34, 30 % and more 8 of 33 (`bychance.txt`).

## The +24 minute

Five to eight fights to route pull 12 against four to six: bound 8 takes route pulls 4 to 8 in two gathers where fewer creatures joined the first (met 6-10 against 6-9). Damage against the
damage expected at the same number of creatures struck is 0.97 against 1.04 (median), mean creatures struck 4.25 against 4.30 (`damage.txt`). Without `wb` (wipe 397 s) and `wf` (two deaths) the four parties end at
513-589 s against 450-576. Six parties cannot tell the damage difference from spread; the additional fights and the gaps between them are the bound's. i1903hu's first gather of 10 replaces the bound.

- `wb` 298 s and `wf` 315 s: a Keen-Eyed Striker 241816 left over from the fight channels 1238439 on one member for 17-24 % a second while the party walks to route pull 10. The Restoration shaman
  walks too (`wb`: Ghost Wolf, Riptide at 290.3, the next direct heal at 296.7). i1903id's rows.
- `wb` 397 s: Arms charged the drawn Matriarch pack 5 s before the stand. One party of six.

## The wave on the corrections

- The second cooldown at such a loss was seen once: `yc` 232 s, Healing Tide 34 s after Spirit Link at 336 % lost, lowest member 20 %; the party lived. In `za` two channels took the party from 100 to 8 % in 2 s: no cooldown rule answers that.
- The wait point was not met: the one hold spot at the head (`zc` 319 s) opened a pull with nothing to gather. It is covered by the unit test only.
- Deaths cannot be compared with run 5: the gather sizes differ.

## Merge note

- No SQL, no rotation rows, no new `Bot.*` key. Files: `BotCooldownPlanner.{h,cpp}`, `BotRotationMgrCooldownOrders.cpp` (two lines; i1903ic and i1903id add to the same file elsewhere),
  `BotPullChainRules.h`, `BotPullApproachOrders.cpp` (a helper `GatherStop` and its two uses; i1903hx and i1903hz changed the file heavily: keep the helper, replace `ChainStopX/Y/Z` and `TrimmedStand`'s `start`).
- Needed from i1903hu's lane (`BotGatherCapacity`): the creatures that join count in the choice of a gather, the second Spirit of Hunger first. Until then the second gather needs a bound.
- Needed from i1903hx: a carry gather whose legs all ended `no_way` does not walk to its boss; from i1903id: a direct heal on a member losing 20 % a second between fights.
- `FitsCalled` counts the called creature on top of a gather already at the limit: the first gather has to leave room for it, or the Berry Bush is not taken at +24.
