# i1881a: BotRotationMgrTick.cpp split by subsystem (behavior-neutral)

Branch `slice/i1881a`, base `bots` 41140603fa. `BotRotationMgrTick.cpp` (8171 lines) becomes ten parts; the helpers two parts
share are declared in `BotRotationMgrInternal.h` and defined once. No function body changed.

| file | lines | holds |
|---|---|---|
| BotRotationMgrTick.cpp | 1247 | UpdateBot, KeepAutoShot, tactic orders (PlanTacticOrders, RunTacticOrders, RunEncounterTactics, NoteRotationIdle), MeleeSwingDelayMs, FightSpan, ClosePoolWait, spell-motion helpers |
| BotRotationMgrHealProject.cpp | 1166 | incoming-damage prediction (predicted enemy casts, hit estimates), IncomingCastPct, ProjectedHealthPct |
| BotRotationMgrTimelineBuild.cpp | 1099 | BuildTimeline, AcquireTimeline, heal effects, kick danger, control names |
| BotRotationMgrHealSwap.cpp | 604 | ResolvePartyHealTarget, NextRotationHeal, IsHealInFlightOn, TryHealSwap |
| BotRotationMgrResurrect.cpp | 358 | ResurrectRange, GetResurrectSpells, TryResurrectPartyMember |
| BotRotationMgrTargets.cpp | 555 | UnitFor, LowestHpOnMapFiltered, CollectSet, EnemiesWithin, peel target, nearby enemies |
| BotRotationMgrCastVerify.cpp | 757 | QueueCastVerification, observed heals/cancels/misses, recent damage, VerifyPendingCasts |
| BotRotationMgrDsl.cpp | 1557 | RunDslRotation, derived spells, the conjure log |
| BotRotationMgrTimeline.cpp | 435 | timeline consumers (TimelineViewOf, external/defensive/group-cooldown casts, kick verdict) |
| BotRotationMgrKick.cpp | 1174 | UpdateKickAssignments, PartyKickPass, PlanKickOrders, ExecuteKickOrders, NoteKickOutcome |
| BotRotationMgrInternal.h | 325 (was 237) | the shared helpers' declarations, types and constants |

## How

`recipe/gen2.py` (the i1206-split generator; `home_of` places a shared helper in the part where it sat, and `EXTRA_USERS`
keeps `NoteConjureCast`/`CheckConjure` and their state in one part) with the line ranges in `recipe/R.txt`, then
`recipe/assemble.py`. Each part keeps the full include list of the old file. A helper one part uses stays in that part's
anonymous namespace; a type, constant or enum two parts use is in the header; a function two parts use is declared in
`BotRotationDetail` and defined once. No namespace-scope object is shared (the conjure state and its two functions are in
BotRotationMgrDsl.cpp).

Observable: `BOT_ROTATION_SITE` (`__FILE_NAME__:__LINE__` in rotation event `site` fields) names the new file and line.

## Body equality

`verify_bodies.py old new...` (`verify_bodies.txt`): 169 top-level items (function bodies from the first `{` outside
parentheses to the closing brace; every other item whole) each occur in the new files, 0 differences. Two definition heads
differ: `EstimateHitDamage` and `SpellHealsOrShields` move their default argument to the header declaration (`/*= x*/`).

## Regression

Den of Nalorakk (`docs/evidence/i1877a/den.stage`, `--suffix a..j`, 10 parties per side staged 11:44 PST on both slices at
once; i1881a = split b210a4b036, i1881b = base 41140603fa; slice conf: no pool, `Bot.Stage.SkipFinderItemLevel = 1`).
`den-runs.tsv`: 10 / 10 runs finished per side, 30 / 30 boss kills per side, 0 deaths, 0 wipes; run seconds median
1312.5 (split) / 1294 (base).

Rotation leg (`rotation-runs.tsv`, `rotation-welch.tsv`; per run the three kills pooled by duration, Welch t on per-run dps):

| spec | n | base dps | split dps | dps delta | cpm base / split | cpm delta | Welch t |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | 10/10 | 53 809 | 53 283 | -1.0 % | 57.9 / 58.5 | +0.9 % | -0.17 |
| Druid-Guardian | 10/10 | 68 837 | 69 277 | +0.6 % | 78.6 / 78.8 | +0.3 % | +0.10 |
| Druid-Restoration | 10/10 | 13 672 | 14 050 | +2.8 % | 41.1 / 41.9 | +2.1 % | +0.49 |
| Hunter-BeastMastery | 10/10 | 114 924 | 121 906 | +6.1 % | 47.7 / 47.4 | -0.7 % | +1.43 |
| Mage-Arcane | 10/10 | 97 751 | 96 599 | -1.2 % | 42.2 / 42.4 | +0.3 % | -0.17 |

All casts per minute within +-5 %, all |Welch t| < 2. No performance claim (a move).

## Checks

Build green (`./dev-loop.sh --stack i1881a`, Werror); `rotation-dsl-tree.py` ok; `bot-state-teardown.py` 0 failing;
`bot-conf-keys.py` ok (283 conf keys); `code-comment-markers.ts` 0 history markers. No `Bot.*` key added.
