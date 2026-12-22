# The way from The Hoardmonger to Sentinel of Winter, and the Sentinel, at +20

Den of Nalorakk (map 2825). Recording read: party run 1 (`../i1903ea/party-run-1`), six +20 parties. Then two waves of eight +20 parties on two builds.

## Result

| | party run 1 | wave 1 (eb627013e15) | wave 2 (0f403e87405) |
|---|---|---|---|
| walking parties at the Sentinel within 900 s | 0 of 6 | 0 of 4 | 2 of 4 (801 s, 895 s) |
| deaths in those 900 s, before the Sentinel pull | 39 in 6 parties | 25 in 4 parties | 9 in 4 parties |
| of them to The Winter Squall | 15 of the 45 on the whole stretch | 2 | 0 |
| Sentinel, parties placed there by `.bots atboss`, first pull | - | 0 of 4 killed (142-332 s) | 4 of 4 killed (203, 205, 222, 261 s) |
| Sentinel, parties that walked there | 0 of 3 killed in the first pull | - | 0 of 2 killed (109.8M and 117.0M of 122M; 260 and 252 s) |

The two walking parties of wave 2 pulled inside the 900 s window and wiped after it. `atboss` and `afterboss` reset cooldowns; a party that
walks to the Sentinel does not get that reset, so the four kills do not show that a whole key kills the boss. No party of wave 2 used Bloodlust in its Sentinel pull.

Both builds ran with the kill-first change of `defect-c-local.diff.txt` in `BotAIAssist.cpp` (a Glacial Tomb 246591 stays a target), which is not
committed here: the held slice i1903gf carries that fix. No wave ran without it, so its share of the change is unknown.

Party xh of wave 2 is left out: a brazier teleport already under way undid its placement 0.7 s after `atboss`, and it never reached the
Sentinel. Party xi, staged on the same build before any result of it was known, stands in its place.

## Part 1: the way there

The stretch takes 411 s in run 26582959 (+24): The Hoardmonger dies at 507.5 s, the Sentinel is pulled at 918.8 s.

Route pulls: `route-ledger-*.txt`. Route pull 13 and 14 are fought with or before The Hoardmonger, 15 is skipped by party run 1's parties
(the staged parties fight it), 22 is walked past. Party run 1's median against the reference: route pull 16 50 / 54 s, 17 101 / 77, 18 66 / 5,
19 73 / 4, 20 378 / 129, 21 375 / 130. The reference opens 18, 19 and 20 within 9 s and fights them together, so only their sum compares:
517 against 138 s.

45 deaths come before the Sentinel pull (`deaths-party-run-1.txt`, each with its last hits), not 48.

| killer | deaths | avoidable by | order that should have handled it |
|---|---|---|---|
| The Winter Squall, Harsh Winds 1252825 | 15 | standing in a shelter, or outside the area | shelter: 6 died under a `regroup` order and 5 under `run_back`, because the recovery order ran first |
| Avatar of Determination | 12 | Pulverize 1240280 (7): leaving the circle; most victims were rooted by Glacial Tomb 1241464 (5 more deaths) | target order on the Glacial Tomb (i1903gf) |
| Glacial Revenant | 9 | Cryo Surge 1239871 (5): 4 yd apart; melee (4) after the tank's death | none spreads the shelter stack; open |
| Frigid Mauler 4, Frostfang 3, Terra Rumbler 2 | 9 | melee on members after the tank's death | the size of the gather; not this slice's |

Are the three killers' hits the logs'? No wrong server value was found. `../i1903ee/hit-table.md` (54 retail runs) has Pulverize, Glacial Tomb and
Cryo Surge at 1.00 of retail before reductions. Scaled from +24 to +20 (1.1 per level, 0.683) that is Cryo Surge 277k and Glacial Tomb 221k a tick;
the recording's largest are 248k and 212k after the victim's own reductions. Pulverize is reduced by armor (909-1117k recorded against 2219k before
reductions), so the recording alone does not check it. Harsh Winds is about 0.89 of retail, a weaker check: the logs name the player as its source.

## Part 2: Sentinel of Winter

- **Winter's Shroud 1235829.** A priority add more than 10 yd from the boss was left to ranged dealers, and these parties have none: at 102 s
  all three dealers were sent back to the boss. References kill each core in 7-50 s, most in 10-20 s, with all dealers on it (`reference-cores.txt`), and
  interrupt nearly every cast. Shroud hits per first pull: 3-33 in party run 1, 11-36 in wave 1, 0-5 in wave 2's four placed pulls, 13 in xb.
  In wave 1 and in xb they land only after dealers die.
- **Raging Squall 1235641.** Bots step out of a tornado and the melee chase walks back through it. The rule added for it is not shown to work: tornado
  hits per minute are 4.9 in party run 1, 4.8 in wave 1's first pulls and 3.4 in wave 2's placed pulls, and single pulls range 1.8-9.6 and 0-5.4.
  The 24 retail runs have 9 in total.
- **Frozen Tempest outside the eye 1297749.** 40 hits in wave 1's first pulls (232-332 s, one 142 s), 18 in wave 2's (203-261 s). The Rimeshatter 1263585
  order that sent a member out of the eye is cancelled now. What is left: a member 15-25 yd from the boss gets its order at the cast's start,
  is knocked back every second on the way, and arrives after the first hits; the tank first steps out of the eye, a hazard to it until its order opens.
- **Bloodlust.** No reference from +20 to +25 uses it at the Sentinel; +24 uses it at route pull 20 and at Nalorakk. In party run 1 it was on cooldown at the
  pull and cast at 80 s and 105 s in two of three pulls; in wave 2 it was never ready or held back.

## Rules built

| rule | code | test |
|---|---|---|
| the shelter order runs before the recovery order, also in a wipe | `BotDungeonMgr.cpp`, `BotShelterOrders.cpp`, `BotShelterPlan.h` | `BotShelterPlan.cpp` |
| a member outside the hazard's area waits at its edge until it can reach a shelter in time | `BotShelterOrders.cpp` | - |
| melee dealers take a priority add no living ranged dealer can reach | `BotTargetPlanner.cpp` | `BotTargetOrders.cpp` |
| nobody soaks a circle outside the one the whole party stands in | `BotSoakPlanner.cpp` | `BotSoakOrders.cpp` |
| a wandering creature is a moving hazard; escapes and the melee chase refuse a walk that meets one | `BotHazardMgr`, `BotAIHazard.cpp`, `BotAIMeleeGate.cpp` | `BotHazardEscape.cpp` |
| `.bots afterboss <member> <encounter>` stages a party where a boss died | `BotStageMgr.cpp`, `BotCommands.cpp` | used by both waves |

## What these parties cannot separate

- 4 of 4 against 0 of 4 at the Sentinel is unlikely to be chance (two-sided Fisher test, p = 0.03), but it is the whole of build 2 against build 1, not one rule.
- 2 of 4 walking parties at the Sentinel against 0 of 4 or 0 of 6; the seconds of a single route pull; the tornado hits; the 9 deaths against 25: 7 of the 9 are two wipes.
- Party run 1's parties walked on from their own fight; the staged ones started with cooldowns reset and with the leftover Keen-Eyed Strikers
  north of the boss, which killed 3 members in wave 1 and 1 in wave 2.

## Open

- Members should be near the eye before Frozen Tempest is cast, and the tank should not avoid it.
- Route pulls 20 and 21: xc and xd wiped there with nine or more creatures and an Avatar of Determination on the tank.
- `EncounterMoveTo` (the tank's `tank_at` walk, the arena walk) does not test for a wandering creature.
