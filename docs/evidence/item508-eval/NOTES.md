# Item 508 - guide step conditions `only` + `future`

## What was built (slice-cond508, branch slice/slice-cond508)
- `src/server/game/Bots/BotGuideCondition.{h,cpp}` (new, globbed by CMake): `ParseBotGuideCondKind`, `EvaluateBotGuideCondition`
  (one row, negate applied, Unknown stays Unknown), `EvaluateBotGuideRole(bot, step, role, unknownValue, count, trace, failing)`
  (rows of one alt ANDed, alts ORed, no rows = pass; `unknownValue` is the role's meaning of unknown: only=true; item 586
  passes false for `complete`), per-role/per-kind true/false/unknown atomic counters, `BotGuideCondMaybeLogCounters` (logs
  every 500 row evaluations: "Guide conditions (kind=true/false/unknown): ...").
- `BotGuideMgr.h/.cpp`: `BotGuideCondKind` enum parsed at load into `BotGuideStepCondition::KindId`; `BotGuideStep::HasOnly/HasFuture`;
  `BotGuideMgr::FindStepById` (loads the step's route for the bot's faction if needed).
- `BotQuestMgr.cpp`: gate right after the `InVehicle` skip (once per (route, step) entry via `State::CondCheckedRoute/Step`):
  `only` false -> `DiagStep "cond only=false skip" (<alt: failing row>)` + `Advance`. `future` with the quest NONE ->
  `DiagStep "cond future: quest not in log, acting anyway"`. `IsStepSatisfied`: `finished` no longer counts NONE when `step.HasFuture`
  (Accept/TurnIn untouched). The frontier scan inherits it; no only-gate there.
- `BotCommands.cpp`: `.bots guide cond <stepId> [bot]` (selected player if no name) and `.bots guide condstats`.
- Slice config only: `Bot.Questing.Debug = 1` in the slice's `configs/bots.d/bots.conf` (DiagStep is silent without it). The
  diagnostics land in **Bots.log**, not Server.log (`observe logs` without a file scans Server.log).

## Decisions
- `item`: bags only (`GetItemCount(id, false)`), no bank.
- `objective_remaining`: Zygor's objective n is taken as the 1-based index into `Quest::GetObjectives()`; quest not in log -> unknown;
  rewarded -> remaining 0; non-storing objective -> unknown. Not exercised in the run (no such row fired), index mapping unverified.
- `reputation_rank` = `GetReputationRank + 1`; `reputation_value` = `ReputationMgr::GetReputation`; `gender` = `GetNativeGender + 2`;
  `walking` = `!IsFlying()`; `indoors` = `!IsOutdoors()`; `chromie_time` = false; `never` = false.
- `achievement` with criteria (arg2) -> unknown (criteria progress not read). `world_phase` -> **unknown (deferred)**: resolving the
  UiMapArt <-> terrain-swap mapping was not attempted inside the budget; those steps always run.
- A missing DB2 entry (faction/currency) -> unknown -> true for `only`.

## Evidence (24 bots, both factions, ~25 min)
Skips (all typed quest_* gates; 24 in the window, faction rows evaluated true for these Alliance bots):
```
Bot 'Raiford' step 64 (talk) quest 0: cond only=false skip (alt 0: quest_active 72708; alt 1: quest_completed 72708)
Bot 'Raiford' step 66 (accept) quest 72709: cond only=false skip (alt 0: quest_active 72708; alt 1: quest_completed 72708)
```
`.bots guide cond 51738 Raiford`:
```
Step 51738 (quest 0, 4 condition rows) for bot 'Raiford':
only: FAIL
  alt 0: faction 0 = true
  alt 0: quest_active 72708 = false
  alt 1: faction 0 = true
  alt 1: quest_completed 72708 = false
```
`.bots guide cond 51783 Raiford` (a future step): `only: PASS  alt 0: faction 0 = true` / `future: PASS  alt 0: future = true`.
Counters (`.bots guide condstats`, end of window):
`only[233]: quest_completed=8/24/0 quest_active=7/24/0 faction=170/0/0` (true/false/unknown). No unknown fired
(no unparsed row sat on a visited step). Only faction, quest_completed and quest_active kinds were reached; level/race/class/skill
etc. were never visited by these bots, so those kinds are untested live (code reviewed only).

## Not met / left
- Acceptance 2 (`cond future` count >= 1): **0**. Bots progressed slowly (Raiford at step 88/1020 of Waking Shores, stuck on a
  turnin); no bot reached a future step. Next future steps on the routes the bots ran:
  Waking Shores (Full Zone): 51783 (order 57, quest 69911), 51893 (order 114); Mount Hyjal: 139204 (3), 38745 (8) quest 25316;
  Feralas: 27275 (2), 27314 (19); Thousand Needles: 28250 (8), 128851 (12); Storm Peaks: 37154 (2), 37256 (33), 37520 (127), 37526 (130), 37774 (211).
  The IsStepSatisfied future change is therefore built but unobserved at runtime; the next run should park a bot at step order ~55
  of the Waking Shores guide (or on Storm Peaks 37154) and read "cond future" in Bots.log, plus check a `future` objective step
  does not stall on its own action while the quest is NONE.
- Also not observed: a skip on faction/race/class/level (the sample was all-Alliance quest_* gates).
- `observe logs --match count` reads Server.log; use `grep -c` on Bots.log (or `observe wait --log Bots.log`).
