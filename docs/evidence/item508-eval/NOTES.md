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

## Run 2 (future + non-quest only observed)

Bots driven: Draven (guid 37, human warrior L5), cursor written offline in `character_bot_route` (guide_key copied from `bot_guide_step.guide` via UPDATE...JOIN, since the key holds literal double backslashes), then `.bots login Draven` + `.bots teleport Draven quest <id>`.
- Future: guide Darkshore (5-70), step 0 (id 24885, quest 13898); `.bots teleport Draven quest 13898`.
- Race gate: guide Azuremyst Isle (1-70), cursor step 13 (route index = rank of (step_order,id) in the guide; id 24308 has rank 13), `.bots teleport Draven quest 9463`. Draven is human, the steps are `race 11`.
- Notes: Bevin (dwarf DK) dropped the Human Starter cursor (no guide for race 3 class 6 / map 609); no Troll bot exists in the roster, so the class gate was not hit - the race gate stands for the non-quest case. Step 5 of Azuremyst (kill 17102) has no spawn and stalls a bot: jump the cursor past it.

Counts on new lines (Bots.log lines after 2275):
```
cond future: quest not in log, acting anyway = 4
cond only=false skip (class|race N) = 2
```

```
INFO Bot 'Draven' step 13 (talk) quest 0: cond only=false skip (alt 0: race 11)
INFO Bot 'Draven' step 14 (accept) quest 9463: cond only=false skip (alt 0: race 11)
INFO Bot 'Draven' step 1 (objective) quest 13898: cond future: quest not in log, acting anyway
INFO Bot 'Draven' step 20 (objective) quest 9506: cond future: quest not in log, acting anyway
INFO Bot 'Draven' step 8 (objective) quest 13522: cond future: quest not in log, acting anyway
--- after the first future step (step 1 quest 13898):
INFO Bot 'Draven' step 1 (objective) quest 13898: cond future: quest not in log, acting anyway
DEBUGBot 'Draven' step 1 travel estimate to (7168, -141) map 1: walk 49 s (approx: great-circle distance, no mmaps path), mount n/a (needs level 10, Apprentice Riding), hearth n/a (homebind on map 0), taxi n/a (the bot is already at the node nearest 
INFO Bot 'Draven' step 1 (objective) quest 13898: objective step's quest is not active (none)
INFO Bot 'Draven' step 2/531 (talk) quest 0 npc 32973: guide point (7446, -330) is 13 yd away
DEBUGBot 'Draven' step 2 travel estimate to (7446, -330) map 1: walk 9 s, mount n/a (needs level 10, Apprentice Riding), hearth n/a (homebind on map 0), taxi n/a (the bot is already at the node nearest the destination (node 26)), portal n/a (no porta
INFO Bot 'Draven' step 2 (talk) quest 0: recorded interaction NPC 32973 for the next objective step
```

```
Step 24885 (quest 13898, 2 condition rows) for bot 'Draven':
future: PASS
  alt 0: future = true
complete (not evaluated by the controller): FAIL
  alt 0: world_phase 62,67 = unknown
--- .bots guide cond 24308 Draven:
Step 24308 (quest 0, 1 condition rows): only: FAIL / alt 0: race 11 = false
--- .bots guide condstats:
Guide conditions (kind=true/false/unknown): only[72]: quest_completed=1/8/0 quest_active=1/8/0 faction=49/1/0 race=0/2/0 area_sub=0/1/0 indoors=0/1/0  
```

Caveat: after `cond future` the bot logged "objective step's quest is not active (none)" and advanced (no stall, no loop); the quest accept that follows is step 10 (accept 13522). The class gate (Troll Starter) was not observed - no Troll bot in the roster (`.bots create` has no usage text); the race gate (race 11) is the non-quest evidence.
