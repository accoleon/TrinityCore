# i1903gw: the gather projection's damage, and the hold before the run back (Den of Nalorakk, map 2825)

Base `slice/i1903gv` (f023ca7f1b7). Offline work on party run 1 and both waves of party run 2; no party was staged.
Two code commits, each can be merged alone: 7abe93411d0 (run back), e77ee3bfeaa (projection).

## Result

- The projection's damage is not 2-3 times too high. In the 20 s after the stand it is about right.
- The correction hardly changes a decision: at +24 the same sizes as before in the replay.
- **A flat bound of 11 or 8 creatures is as good as the rule or better.** The rule under a bound of 11 is the best at +24.

## Part 1: the damage, on the same seconds

First gathers of 16 at +24, median of the parties still whole (`spans.txt`), M a second:

| s from the first creature fighting | recorded | projected | projected from the recorded stand |
|---|---|---|---|
| 0-20 | 0.1 | 0 | 0 |
| 20-30 | 4.0 | 0 | 3.7 |
| 30-40 | 7.0 | 0 | 7.4 |
| 40-50 | 4.3 | 0 | 6.2 |
| 50-60 | 4.1 | 6.3 | 5.0 |

- To the first death a party deals 3.2M a second, 2.3 times less than 7.4M. The draw's share of the time is x1.71, the stand x1.46.
- Of the stand's part x1.14 is haste and cooldowns that end, which the projection has too. x1.24 is left (medians, so the factors do not multiply exactly).
- The projected draw is 51 s, the recorded one 22-31 s. The projection starts its damage late, which makes it cautious.

What was wrong:

| term | finding | now |
|---|---|---|
| exponent, M | too steep: 0.82 of the recorded damage at 1-2 creatures, 1.19 at 16 and more (`fit.txt`) | 2.0 n^0.45 (was 1.4 n^0.6) |
| cooldowns | all running give +45 to +52%, not +100% | `BURST_GAIN` 0.5 |
| haste | +39 to +40% fitted, 30% counted | unchanged |
| single-target seed, factor 2.5 | not separable from M | unchanged |
| learning | `Learn` moves M and a after one lost gather (M 1.0-1.9, a 0.25-0.77). It learned seconds with haste and cooldowns as the curve, and the projection multiplied both on top again | each second divided by what ran in it (`OverCurve`) |

Fit: each half of the parties, judged on the other. Half 0 gives M 1.87, a 0.40, cooldowns 0.52; half 1 1.69, 0.43, 0.45 (M without cooldowns; x1.17 for the code's form).
The rounded values were set **with both halves in view**. On the other half the pooled fit is no better than the old curve (party error 0.23 and 0.19, old 0.22 and 0.19).
The gain is in the learned prediction of the next gather, mean |log| by party and half (`learn.txt`):

| | all | +24 |
|---|---|---|
| before | 0.376, 0.438 | 0.220, 0.275 |
| seconds divided only | 0.383, 0.446 | 0.290, 0.309 |
| now | 0.329, 0.399 | 0.186, 0.216 |

Dividing the seconds alone is no gain; it needs the new seed curve.

## Part 1: creatures that join (`extra.txt`)

- Starvation Effigies: the first 5-6 s after a Spirit of Hunger's first contact, then one every 25-26 s, 3.53M health at +24. Up to 8 in a gather. Now counted from the Spirit's SmartAI timer while it lives (`Target::Summons`, `proj_summoned` in the `decide` row). Their damage was in the Spirit's row already.
- The Spirit patrol 11000504 joined at 28-53 s and no `decide` row named it. The search reached 120 yd from the tank only; i1903gi's change to it is on this base. Not verified in a run.
- Members walking out of areas and members dead: x1.01 to x1.06 of the damage. Not modelled.

## Part 1: the reference's gather

The test keeps the Striker's measured 1071k. With it a member ended at 48 s, because the projected strikes changed between the Spirit and the Strikers by health and kept all of them alive.
The bots hold a creature whose spike takes a whole pool until it is dead (`BotAI::ChainHealthSwitch`). The projection does the same now, and the test passes with 340k healing and more (the reference has 365k).

## Part 1: what it decides

Recorded gathers with the creatures really met (`rule.txt`), foreseen of those with a death / false of those without, by half:

| | before | now |
|---|---|---|
| +24 | 13 of 16, 4 of 23; 12 of 15, 1 of 26 | the same |
| +20 | 5 of 11, 3 of 32; 5 of 15, 0 of 22 | 5 of 11, 2 of 32; 7 of 15, 0 of 22 |

Every decision replayed with the seed rows (`sizes.txt`), deaths by i1903gp's rates:

| | creatures a gather | s a creature with the deaths' cost | members lost for 100 creatures |
|---|---|---|---|
| +24 rule before and now | 8.4 | 25.9 | 27 |
| +24 rule, at most 11 | 7.2 | 25.0 | 24 |
| +24 at most 11 | 7.7 | 27.7 | 28 |
| +24 at most 8 | 6.5 | 26.9 | 25 |
| +20 rule now (before 15.1, 12) | 12.3 | 15.2 | 13 |
| +20 at most 11, with or without the rule | 7.5-7.7 | 12.5 | 7 |
| +20 at most 8 | 6.0 | 12.8 | 6 |

The median +24 party to the end of route pull 12, the Spirit of route pull 7 alone in every way:

| | gathers | s with the deaths' cost | members lost |
|---|---|---|---|
| rule before and now | 13+3+1+13+4 | 959 | 8.8 |
| at most 11 | 8+8+1+8+9 | 843 | 6.8 |
| at most 8 | 8+8+1+8+5+4 | 857 | 6.0 |
| at most 6 | 5+3+6+2+1+5+3+5+4 | 833 | 2.4 |

Limits: the rates come from few large gathers, the replay does not learn the entry rows, a death's cost at +20 is taken from +24, and 833-857 s is no real difference.
`Bot.Dungeon.GatherMaxCreatures` stays 0 here; 11 is what these numbers support.

## Part 2: the hold before the run back

`Map::VisitNearbyCellsOf` updates only what is near a player: 170 yd here. The dead stand at the entrance about 3 s after the last death. A wiped creature whose home is farther stops on its way there, evading and "moving", until a player comes near. `StillResets` stayed true to its 90 s bound.

Party run 2, second wave, wipes with all members dead (`runback_frozen.txt`): farthest home at most 186 yd, 0 of 8 holds ran to the bound (8-49 s). 271 yd and more: 11 of 13 did.
They were the packs of route pulls 10-12 and those after The Hoardmonger, not a patrol, an Effigy or a boss. The creature's state is not in the recordings; it follows from the code and the distances.

Now a creature no player is near enough to update holds nobody back (`BotRecoveryRules::MapUpdates`).

## What the next party run must show

| part | read | pass | fail |
|---|---|---|---|
| 1 | `decide` rows with a Spirit: `proj_summoned` | 1 and more | 0 |
| 1 | `decide` rows: `patrols` in the first gather, when the Spirit patrol then joins | names 11000504 | empty again |
| 1 | outcome damage in the 20 s after the stand over the projected | 0.8-1.25 by party | outside for most |
| 1 | `damage_mult`, `aoe_exp` after the first gather | near 2.0 and 0.45 | M at 3.0 or a at 0.2 (the clamps) |
| 1 | gathers of 12 and more at +24 | not above one death in three | as recorded, 3 of 4: set the bound to 11 |
| 2 | `wipe_hold` after wipes with all dead | ends within 50 s, also at route pulls 10-12 | 90 s |
| 2 | `wipe_hold`: `resetting_player_yd` | at most 170 | more |
| 2 | deaths on the run back | none to the wiped pack | a creature that woke on the way |

The pass values are set here, not measured.

## Checks

Offline tests: 748022 assertions in 614 cases pass. Build and boot at e77ee3bfeaa, `boot-check.txt` 4 of 4 (no `Missing name`), `wow-sql-migration check` ok, `bot-state-teardown.py --ref slice/i1903gw` 0 findings.

## Rebuild

`extract.py` and `haste.py` write `/tmp/gw/g_*.pkl` from the recordings, `../i1903gf/extract.py` the `/tmp/gw/pk/r5.pkl`, `r6.pkl` and `/tmp/gp/pr1.pkl`, `../i1903gp/extract.py` the older gathers. Then `secs.py`, `fit.py`, `learn.py`, `spans.py`, `extra.py`, `rule.py`, `sizes.py`.
