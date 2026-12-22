# i1903he: slice/i1903gh merged onto merge round B, and The Hoardmonger at +24 (item 1903)

Base `slice/i1903ha` 94d1a2b924b. Map 2825, boss 241812.

## The merge of `slice/i1903gh` (79d4240b4eb)

| file | settled |
|---|---|
| `BotCooldownPlanner.h` | gh's `OwnGuard` parameter and text, this side's wrapped comment |
| `BotRotationMgr.cpp` | both gates: gh's window lead in `raid_cooldown_window`, this side's `tank_hit_ms` |
| `BotRotationMgrCooldownOrders.cpp` | `DefensiveHeldForWindow`, see below |
| `tests/game/BotGateRules.cpp` | both test cases |
| `2026_12_18_01_characters_bot_rotation_generated.sql` | regenerated from the merged `.dsl` files (`compile_dsl.py --migration`) |
| `2026_12_21_23_world_bear_form_rage.sql` | is `2026_12_21_27_world_bear_form_rage.sql` |

Decisions both sides changed:

| decision | this side | gh | merged rule |
|---|---|---|---|
| is a defensive kept for a later burst (`DefensiveHeldForWindow`) | released when an aura nobody removes would leave 25 percent or less | kept when no loss is ahead, however low the health; raid windows are part of the whole-fight plan | no loss ahead: kept. Loss ahead: kept only while health, the aura's end and (projection or half health) stay above the floor. An aura that takes the member under the floor is a loss ahead, so gh's rule never undoes this side's release |
| when does a policy window start (`CollectUpcoming`) | the cast's victim branch comes before the test for follow-up hits, so a plain cast at the tank is listed too | the window counts from the cast's end, not its start | both: a rule's window from the cast's end; a cast at the victim without a rule is a tank hit, external only with follow-up hits |
| a melee walk past ground (`UpdateCombatPosture`) | stops the chase where every spot lies past a wandering creature | walks round lasting ground in point legs, not a chase | the wait stops such a leg too. Written in the merge: this side's test read the chase only, a leg would have walked on into the creature |
| who may move a soaker (`MoveOwnerRefuses`, `BotSoakPlan`) | a soak order is cancelled when its circle keeps the soaker out of the whole party's circle | a live soak claim refuses every chase but the kick | both: the claim ends with the cancelled order |
| when is a cooldown ready (`PlanExternalOrders`) | a tank hit asks for an external only when marked | spells with charges read their charge's recovery | both, no contact |

Merge commit: 50978f4b440. No server ran on the merge alone; wave 1 ran on it plus the bellow 6 fix.

## Changes after the merge

| commit | change |
|---|---|
| 4f97f733ee9 | bellow 6: `next-bellow6.diff.txt`, with the caster on windows and rows, so another creature's window within `BOT_COOLDOWN_PLAN_SAME_EVENT_MS` is not answered by this boss's row |
| 228031f5604 | the slam: `BotAI::UpdateConeBossStand` (healer and ranged dealers stand from melee reach + 1 to + 6 yd, beside or behind a boss whose timeline holds a front arc of 20 yd or more, and go to a leap's end at once); `BotHazard::NearestConeExit` (the way out is square to the arc's edge); an escape longer than 40 percent of what the cast leaves is urgent: movement spell first, no cast; Spirit Walk is for every walk |
| f5ab16541a0 | the window about to land is weighed with the damage its event has shown since its row was planned |

## The waves (eight +24 parties each, first pulls; beside i1903gh's last wave)

| | i1903gh change 7 | build 1 (4f97f733ee9) | build 2 (f5ab16541a0) |
|---|---|---|---|
| kills | 1 (301 s) | 4 (275, 286, 290, 357 s) | 3 (267, 272, 294 s) |
| first deaths by last enemy spell | bellow 4, throw 3, slam 1 | bellow 4, throw 3, none 1 | throw 2, Bonespiked 2, bellow 1, Toxic Spores 1, none 2 |
| bellow 6 reached / with a raid cooldown | 8 / 1 | 7 / 3 | 6 / 5 |
| bellow 2 / 3 / 5 without a raid cooldown | 1 / 1 / 1 of 8 | 3 / 2 of 8, 2 of 7 | 3 / 1 / 6 of 8 |
| healer over 20 yd from the boss as the slam lands | 20 of 46 | 15 of 46 | 4 of 51 |
| members hit by the slam | 1 | 1 | 0 |
| healer's Bonespiked damage a minute | 39k | 48k | 70k |

Eight pulls a build show counts, not rates; build 2 is not shown to be better or worse than build 1 in kills.

- Wave 1 began with an empty learned damage table (new database), wave 2 with a filled one. The stale weight fixed in f5ab16541a0 comes from
  that (`replan-loss.txt`: rows lost as the bellow's cast begins, 7 of 36 in wave 1, 1 of 27 in wave 2), so the drop is not the fix's alone.
- Bellow 5 lost its cover in build 2 (6 of 8 without). Not examined.
- Health potions are carried and used: 55 `consumable used` rows of 271884 in wave 1, its trash included.
- The slam's time is taken as bellow hit + 8.7 s, not read from the cast.

## Read, not changed

- Why the two i1903gh healers died in the slam: one kept its place 31 yd out and picked a spot 32.6 yd away with 24.5 yd of running left (`late`);
  the other's row reads `escape_too_far`, 18 spots tried and all 18 refused for their path (`rejected_path`, `path_type` 4, at the north rim).
- Three throws on one member: the member is healed about 0.25 to 0.6M between throws of 0.52 to 0.67M and is not back to full, so three throws
  in 4.4 s kill it without a defensive (`first-deaths-build*.txt`). The draw has not been compared with the logs' distribution.
- Arms and Outlaw lose most of their casts 25 to 35 s after a bellow (`lost_casts.py`), with `take_spot_behind`, `ground_turn` and hazard
  escapes from `Bonespike Slam` ground in the same steps. The cause is not established. Outlaw's casts that start a global cooldown were not counted.

## What the next party run must show

| line | take back when |
|---|---|
| no member hit by 1235129 at The Hoardmonger | the healer is hit from its near stand |
| `Combat.spacing.posture what=cone_stand`, healer under 15 yd as the slam lands | `cone_stand_none` repeats, or the healer's Bonespiked damage stays above 70k a minute |
| a raid cooldown at bellow 6 in most parties that reach it | bellows 2 and 3 lose theirs more often than in i1903gh |
| the same stand at other bosses with a wide front arc in a timeline | a healer there loses reach of the party |
| a melee dealer near a wandering creature with ground areas about: `wander_wait`, then on | it stands waiting without end |

World thread stalls: `Server.log` had no `stall` line when read after wave 1 (host load 5 to 48); not searched for wave 2.
