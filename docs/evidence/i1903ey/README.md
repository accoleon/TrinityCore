# i1903ey: Sentinel of Winter and Nalorakk at +24, ability by ability (item 1903)

Offline run on `slice/i1903ea` 9ac5fad7b0e. No party was staged: what the bots now do is checked by build, boot, unit tests and by
replaying logged hits, not in a fight. Reference: Rq8vjW6TXLaMwYPA#1 (+24) and the stored timed runs +21, +22, +23, +25. Scripts, casts and
hit sizes were settled by `../i1903dv`, `../i1903dw`, `../i1903ee` and are not measured again; this set adds what each member does.

## What was wrong

1. **The party did not see Nalorakk's damage coming.** The raid cooldown planner, the held defensives and the defensive orders read a
   boss's EventMap. Nalorakk's Mythic cycle does not run from it, his guide block had no `raid_cooldown` line, the bar of Overwhelming
   Onslaught names Zul'jarra (so it threatened nobody), and Echoing Maul was a third of a hit on everybody although three known bearers carry
   its mark for 4 s. In the six archived pulls (`../i1903j`) the only predicted deadly hits are 6 of Forceful Slam 1297797; none of Onslaught or Maul.
2. **Frozen Tempest was missing from the projection**: its aura is on the boss, so its ticks were given to no member.
3. **A boss's first pull had no window weight.** Weights come from learned damage; without it a window counted as 1 damage and nothing was held for it.
4. **A melee member ran through Forceful Slam**, 3 of 16 slams in those pulls. It left the circle at the cast's start, chased again with 1.5 s left, and the
   escape then chose the spot behind the boss, 10-18 yd across the circle. At +24 the slam is 5929k-6227k.
5. **The Feral has nothing for a mark when Barkskin is down.** A mark takes 105% of its health; the reference shifts to Bear Form.

## Sentinel of Winter 244100

"hits": per member and fight at +24. "left": landed and absorbed over unmitigated, members other than the tank. Script lines are in `boss_sentinel_of_winter.cpp`.

| ability | retail (from the pull, 63.1 s cycle) | hit at +24 | hits | absorbed / left | what the reference does | our script | our bots | mark |
|---|---|---|---|---|---|---|---|---|
| melee | every 2 s | 2421k | tank | 41% / 52% | Brewmaster rotation | same | tank rotation | same |
| Glacial Torment 1235549 | 7.0, 3 targets, 9 ticks in 16 s | 519-544k | 7.0 | 2% / 72% | Purify Spirit 77130 at once on one (0.5-1.0 s), the others heal through or wait (up to 16 s) | same | `BotDispelPlanner.cpp` `PlanDispels`, one 77130 per cooldown; ticks on the member are projected | same |
| Raging Squall 1235635, tornado 1235641 | 13.0, one impact per member | 2724k / 1167k | 0 | - | stack, then walk off | same | guide `hazard 1235623 cast_spots`; `bot_hazard_creature_reach` 244696 | same by rule, not seen in a fight |
| Shattering Frostspike 1235795 | 25.2, two cores 15 yd to the sides | 2964-3113k | tank 1 | 44% / 55% | walk off; the tank holds the north wall | same | `NotePendingImpact`; no wall hold | different (open) |
| Winter's Shroud 1235829 | back to back from each core | 778k | 0-1 | 12% / 77% (+25) | cores killed in 8.5-30 s, kicks | same | `priority 244759`; `BotKickPlanner.cpp` `PlanKicks` | same by rule |
| Rimeshatter 1263590 | 6 s after a core dies | 467k | 0.8, tank less | 17% / 62% | one member stands in it | same | `soak ... 1263585 soakers 1` | same by rule |
| Rime Detonation 1263597 | an empty circle | 1245k | 0 | - | does not happen | same | - | same |
| Frozen Tempest 1235658 | 50.6, 4 s cast, 9 hits in 8 s | 296-311k | 27 | 3% / 61% | into the eye; Feint every cast, Barkskin, Spell Reflection, Astral Shift; +25 adds Rallying Cry, Healing Tide and Spirit Link Totem | same | two `soak` lines, `raid_cooldown 1235656`; ticks were not projected | **missing, fixed** |
| outside the eye 1297749 | over 10 yd from the boss | 1167k/s | 0 | - | nobody at +24 | same | same soak | same by rule |
| Blizzard's Wrath 1236289 | past the arena's edge | 1481k | tank 4 | 38% / 70% | the tank, at the north wall | same | `arena 4582 -5210 radius 29` | same by rule |

## Nalorakk 246404

Script lines are in `boss_nalorakk_loa_of_war.cpp`; times are from the pull, 65 s cycle.

| ability | retail | hit at +24 | hits | absorbed / left | what the reference does | our script | our bots | mark |
|---|---|---|---|---|---|---|---|---|
| Echoing Maul 1242887 | 5 and 30 (lands 4 s later), 3 marks | 1466-1556k | 5.2 | 5% / 60% | carried apart; every mark meets Feint, Astral Shift, Spell Reflection, Defensive Stance or Bear Form, 1-2.6 s ahead | same | `BotAICarried.cpp:370` (54 of 54 marks alone within 8 yd); hit unknown to the defensives | **different, fixed** |
| Overwhelming Onslaught 1297793 | 13 and 38 (hits 8, 9, 10 s later) | 2409-2530k x 3 | 21 | 2% / 13% | behind Zul'jarra; Feint every time, Barkskin every second time; Spirit Link Totem at the 1st and 7th, Healing Tide Totem at the 2nd | same | `BotAICover.cpp:137` (49 of 51 hits with all five behind her); no defensive, no raid cooldown | **missing, fixed** |
| Forceful Slam 1297797 | 23 and 48, 5 s cast | 5929-6227k | tank 6, others 0 | 42% / 53% | the tank alone; Celestial Infusion, Fortifying Brew | same | `BotAITankStand.cpp:219` (16 of 16 soaked); a melee member inside 3 of 16 | **different, fixed** |
| Fury 1243002, Echoing Fury 1243408 | 54; one Echo a second | 509-544k | 3.2, tank 17 | 5% / 83% | the tank blocks most | same | `BotAICarried.cpp:134` (36 blocked, 0 reached her) | same; the tank's share is not compared |
| Spectral Slash 1255577 | touching an Echo | 623k | 2.0 | 1% / 56% | avoided | same | reach row 247301 | same by rule |
| Demoralizing Scream 1262253 | an Echo or slam reaches her | 1157k | 0 | - | avoided | same | - | same |
| melee | every 2 s | 2767k | tank | 44% / 57% | - | same | - | same |

## Packs carried into both bosses

`ref-adds.txt`: at +21 to +25 every party fights Sentinel of Winter with route pull 22 (3 Frostfangs, 2 Frigid Maulers) and a Terra Rumbler alive for the first 45-127 s,
and Nalorakk with g70 (2 Bonded Beasttamers, 2 Loyal Saberfangs, 1 Stormbound Mystic) joining at 4-17 s (+22 to +25) and living to 83-197 s. Our guide kills route pulls 22 and 26
first. That is easier for the party and costs their separate kill time. The guide grammar has `into 244100` and `into 246404`. Not changed: it is a choice of route and clock.

## Projection at +24 (`projection.py`, `projection.txt`)

Share of a hit left per specialization from the logged auras, times the +24 hits, over the +24 member's health. Nothing healed between hits, no Leech, no
raid cooldown; the five sheets match the reference (`../i1903ei`), so the shares hold for ours where the same defensive stands.

| cast | Feral none / own | Outlaw none / own | Restoration none / own | Arms none / own |
|---|---|---|---|---|
| Overwhelming Onslaught, 3 hits in 2 s | 119% / 75% | 109% / 63% | 103% / 58% | 103% / - |
| Echoing Maul mark | **105%** / 46% | 92% / 67% | 88% / 54% | - / 72% |
| Frozen Tempest, 9 hits in 8 s | 202% / 141% | 196% / 118% | 162% / 91% | 184% / 148% |

- Before: the Feral dies to a mark without a defensive even at full health, and all four are at or past death in every Onslaught unless healed inside 2 s. The reference had no
  death in either fight, with a lowest health of 14% (Onslaught, Arms), 7% (Maul, Outlaw) and 15% (Tempest, Arms).
- After: the Feral takes a mark in Bear Form (84% of 1.25 x its health), and Feint, Barkskin and Astral Shift stand where they are ready. **Arms has no defensive for an Onslaught, and
  neither had the reference (0 of 99 hits)**: healing between the ticks and the raid cooldowns decide it. That is the open risk, with the healer (`i1903es`).
- Tank: the reference Brewmaster lost at most 1002k to a slam and was lowest at 32%. Ours has the same rules by `../i1903ei`; without the carried packs its load is lower.

## Reaction time in our own pulls (`../i1903j`, Mythic; older builds)

Every movement rule was in time: marks alone 54 of 54, cover 49 of 51 hits, slams soaked 16 of 16, no Echo reached Zul'jarra. The exception is fault 4. A walk costs the
bot 0.5 s of reaction in the escape budget, so a 5 s cast leaves it about 31 yd and the last 1.5 s about 7 yd. No archive holds a Sentinel of Winter pull on the present script.

## Changes

| what | where |
|---|---|
| A declared cast names a known unit, several hits, their interval and the share a barrier leaves | `ScriptedCreature.h` `ScriptedCastTimeline::UpcomingCast` |
| A hit on each mark's bearer; three Onslaught hits, before the cast, during it and during the aura | `boss_nalorakk_loa_of_war.cpp:753`, `:768`; `nalorakk_mythic_cycle.h` `OnslaughtHitsLeft` |
| Frozen Tempest's remaining hits declared; a self aura's ticks reach the members the triggered spell reaches | `boss_sentinel_of_winter.cpp:169`; `BotRotationMgrHealProject.cpp` `IncomingShare`, `AppendBossCast` |
| Raid damage windows and tank hits from a declared timeline | `BotRotationMgrCooldownOrders.cpp:151` `CollectTimelineWindows` |
| Window weight from spell data while nothing is learned | same file, `:134` `SpellDataDamage` |
| `raid_cooldown 1297792 from 7000 to 11000` | `den-of-nalorakk.guide.diff` (whole patch for the root guide, holds `../i1903ea`'s), compiled into `2026_12_18_02` |
| An escape from an announced impact must arrive before it lands | `BotAIHazard.cpp:976`, `BotHazardMgr.h` `EscapeBudgetYd` |
| Bear Form just before a hit of 80% of the Feral's health with no defensive standing | `103_feral.dsl`, rotation SQL in its own commit |

The last four but one reach other content: the weight changes The Hoardmonger's and every raid boss's first pull, the escape budget every announced impact.

## Checks

| check | result |
|---|---|
| build and boot at 4a418e42c49 | clean, running revision equals the head |
| `docker exec -u 1000 wow-i1903ey-builder bash /src/tests/run-offline-tests.sh /build/offline-tests` | 719360 assertions in 410 cases pass (3 new cases) |
| `boot.check` | 4 of 4 (`boot-check.txt`) |
| `dslcheck.py --check-engine`, `compile_dsl.py --verify-migrations`, `--check-spells`, the five DSL and event schema tests | pass; 13 no-owner findings as before |
| `bot-state-teardown.py` | 14 findings, as before |
| `wow-sql-migration check` | ok; no new migration id |
| DBErrors.log against this slice's boots before the change | no new line |
| failed `Validate()` | 53, as before |

The new tests cover the hit count of a running Onslaught, the declared damage and the escape budget. The window collection, the bearer hits and the Bear Form row need a server.

## Open

- Learned damage is keyed by creature, spell and difficulty, not by key level (`bot_enemy_spell_damage`). A database that learned at +2 under-reads +24 by up to seven times until
  about the first hits at the new level. The slice has no Mythic Keystone row for either boss. Owner to decide.
- The tank does not hold Sentinel of Winter at the north wall (`tank_at`, slice i1903dm).
- Whether to carry route pulls 22 and 26 into the bosses.

## Numbers for the one combined +24 run

`DB` is the run's telemetry database. Each pull; "before" is `../i1903j`, Mythic.

| check | command | before | expected |
|---|---|---|---|
| raid damage windows planned for driver 1297792 | `sqlite3 DB "select count(*) from event where type='cooldown_plan' and json_extract(payload,'$.driver')=1297792"` | 0 | more than 0; Spirit Link or Healing Tide Totem at one of the first three Onslaughts |
| predicted hits by driver | `sqlite3 DB "select json_extract(payload,'$.driver_spell'), count(*) from event where type='defensive_hit' group by 1"` | 1297797 only | also 1242887 and 1297793 or 1297792; at the Sentinel 1235656 or 1235658 |
| Feint standing at an Onslaught | auras on the 1297793 rows | - | most (reference 70 of 99 hits) |
| Bear Form, Barkskin or Survival Instincts standing at a mark on the Feral | auras on its 1242887 rows | - | all |
| Forceful Slam on a member other than the tank | `Server.log`, `Forceful Slam 1297797 at .* hits [2-5]` | 3 of 16 | 0 |
| marks with another member within 8 yd | `Server.log`, `mark expires on .* [1-4] within 8 yd` | 0 of 54 | 0 |
| members behind the barrier | `Server.log`, `behind the barrier:` | 49 of 51 with all five | the same or better |
| deaths, both bosses | `telemetry <slice> encounters` | - | 0; watch Arms in Onslaught |
| cast times, hit sizes, soaks | `../i1903ea/README.md`, "Sentinel of Winter" and "Nalorakk" | | as there |
