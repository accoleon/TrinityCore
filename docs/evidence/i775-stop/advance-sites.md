# Item 775 - every Advance / AdvancePastQuest / FailStep site in BotQuestMgr.cpp, with its verdict

Lines are `src/server/game/Bots/BotQuestMgr.cpp` at commit 817cfff6fb. `advance` = the step is done,
satisfied, or a correct skip; `stop` = `FailStep` (relog retry once, then `bot_stopped` + logout) with the
stop reason in the `reason` column.

| line | function | site | verdict | reason / why it stays an advance |
|---|---|---|---|---|
| 4518 | UpdateBot | step-point gameobject use credited its quest (Death Gate) | advance | credited |
| 4707 | UpdateBot | died DEATH_GIVEUP_COUNT times with no progress (was: give up quest / "skipping it") | stop | `step_kills_bot` |
| 4744 | UpdateBot | kept entering a ground hazard (HazardAvoidCount >= 5) | advance | brief: the ground hazard stays an advance |
| 4801 | UpdateBot | `|invehicle` leg | advance | brief: `|invehicle` stays |
| 4819 | UpdateBot | `|only` condition false | advance | brief: `cond only=false` stays |
| 4861 | UpdateBot | quest in `GivenUpQuests` (now only quest_declined) skipped as a unit | advance | structural skip (QM:4891 consumer) |
| 4934 | UpdateBot | talk/target, no npc id, quest given, no gossip/TALKTO credit | stop | `talk_no_npc` (780's 254 `talk_unbound` rows) |
| 4941 | UpdateBot | talk/target, no npc id, no quest | stop | `talk_no_npc` |
| 4944 | UpdateBot | talk/target with an npc id: interaction NPC recorded | advance | the leg's job is done |
| 4951 | UpdateBot | `tip` line (no-op handler) | advance | text for the player; 0 tip rows on world maps in this import |
| 4955 | UpdateBot | no handler for the action | stop | `no_handler` (`fpath` now parses as goto, `ding` has DoDing) |
| (RefuseTargetAboveBot) | UpdateBot -> RefuseTargetAboveBot | target above the bot by > MaxTargetLevelDelta (was: give up / skip) | grind | `Grind`; ledger `step_target_too_high` + `level_grind` |
| 5209 | Grind | no killable mob within GrindRadius for 60 s | stop | `level_grind_failed` |
| 5297 | Grind | GrindBudget minutes spent | stop | `level_grind_failed` |
| 5316 | DoDing | `ding` row without ding_level | stop | `ding_no_level` |
| 5326 | DoDing | level >= N | advance | gate met (closes the grind's `level_grind` row) |
| 5445 | SkipSatisfiedSteps | satisfied step | advance | brief: satisfied steps stay |
| 5996 | AdvancePastQuest | the unit skip's loop (callers: 4861, 8095, 8117 only) | advance | structural only |
| 6278 | AbandonSpentStep | turn-in retries spent, ender never took it | stop | `DiagnoseTurnInFailure` reason (`turnin_*`, `reward_rejected`) |
| 6295 | AbandonSpentStep | objective/collect/complete/click budget spent in place | stop | `RecordObjectiveDefect` (`objective_unhandled` / `objective_no_credit`) |
| 6312 | AbandonSpentStep | travel budget spent, quest incomplete | stop | `objective_unreachable` |
| 6342 | AbandonSpentStep | travel budget spent on an accept | stop | `accept_unreached` |
| 6365 | AbandonSpentStep | any other spent budget (was: "timed out, skipping") | stop | the step entry's ledger key, else `step_timeout` / `travel_timeout` / `no_coordinate` |
| 6409 | MoveToResolved | no coordinate, but the step's credit landed | advance | credited; otherwise it waits (was: "no usable coordinate; skipping") |
| 6642 | DoGoto | goto coordinate unresolved | stop | `goto_unresolved` |
| 6650 | DoGoto | arrived | advance | done |
| 6720 | FinishTravelPlan | the step's travel plan landed | advance | done (travel code untouched) |
| 8013 | DoAccept | accept with no quest id (prose) | advance | brief: stays |
| 8023 | DoAccept | quest already in the log | advance | brief: stays |
| 8034 | DoAccept | no quest_template | stop | `quest_missing` |
| 8095 | DoAccept | prerequisite was itself declined (structural) | advance | structural decline of the successor ("declining quest ..."), see note |
| 8101 | DoAccept | prerequisite missing, no rewind possible (was: successor cascade) | stop | `prereq_missing` |
| 8117 | DoAccept | TakeQuestFailure::Structural | advance | `quest_declined` (correct skip) |
| 8122 | DoAccept | TakeQuestFailure::Other | stop | `not_takeable` |
| 8128 | DoAccept | TakeQuestFailure::Variant | advance | correct skip |
| 8143 | DoAccept | quest log full, nothing to drop | stop | `quest_log_full` |
| 8267 | DoAccept | accepted | advance | done |
| 8312 | DoAccept | gameobject starter refused, no item source | stop | `no_starter` |
| 8327 | DoAccept | item starter unusable | stop | `no_starter` |
| 8336 | DoAccept | no giver of any kind | stop | `no_starter` |
| 8344 | DoTurnIn | turn-in with no quest id (prose) | advance | same as the accept prose line |
| 8353 | DoTurnIn | quest not in log (NONE/REWARDED/FAILED) | advance | satisfied, or the turn-in of a variant/declined accept |
| 8382 | DoTurnIn | turned in (self/auto) | advance | done |
| 8448 | DoTurnIn | turned in at the ender | advance | done |
| 8477 | DoTurnIn | gameobject ender refused | stop | `no_ender` |
| 8486 | DoTurnIn | no ender id | stop | `no_ender` |
| 8947 | UseGameObjectQuestSource | turned in at gameobject | advance | done |
| 8981 | UseGameObjectQuestSource | accepted from gameobject | advance | done |
| 9013 | UseItemQuestSource | accepted from item | advance | done |
| 9716 | CreditGossipSelectObjective | gossip credited the objective | advance | credited |
| 9981 | DoKill | kill step's quest not in log (NONE/REWARDED/FAILED) | advance | satisfied / variant |
| 9989 | DoKill | quest complete | advance | done |
| 10016 | DoKill | no creature credits the remaining kill objective | stop | `kill_no_target` |
| 10125 | DoKill | interaction target is not objective/starter/ender | stop | `interaction_no_credit` |
| 10154 | DoKill | interaction credited, quest complete | advance | done |
| 10323 | DoHint | objective step's quest not active (NONE/COMPLETE/REWARDED) | advance | satisfied / variant |
| 10414 | DoHint | item objective has no drop source | stop | `no_drop_source` |
| 10797 | DoHint | nothing left to try (was: give up, unactionable) | stop | `objective_step_unactionable` |
| 10817 | DoHint | hint reached, remaining objective has no handler type | stop | `objective_unhandled` |
| 10824 | DoHint | hint reached, remaining objectives handled by later steps | advance | normal hint |
| 10838 | DoHome | hearth already bound here | advance | satisfied |
| 10891 | DoHome | no innkeeper near the home point | stop | `home_no_innkeeper` |
| 10912 | DoHome | bound (or the core refused the bind on an instance map) | advance | done |
| 10936 | DoClick | click names a gameobject with no template | stop | `click_no_gameobject` |
| 11026 | DoClick | clicked | advance | done |
| 11065 | DoUse | open interaction objective, quest item missing | stop | `quest_item_missing` |
| 11073 | DoUse | open interaction objective, item carried, no target in the world | stop | `use_no_target` |
| 11081 | DoUse | no open interaction objective / use with no quest | advance | nothing for the use to credit |
| 11094 | UseStepPointGameObject | step-point gameobject credited | advance | credited |
| 11321 | TryUseQuestItemOnObjective | item self-use already done on this step (unreachable target) | advance | the use was the deliverer |
| 11516 | RewindToQuestObjectives | ledger says the quest's steps are unactionable | stop | `objective_step_unactionable` |
| 11547 | RewindToQuestObjectives | REWINDS_BEFORE_GIVING_UP rewinds, no progress | stop | `objective_no_credit` / `objective_unhandled` |

Note on 8095: the brief removes the DoAccept successor cascade. One case of it is kept: when the blocking
prerequisite is in `GivenUpQuests` *as quest_declined* (an exclusive-group sibling or cooldown the core
refused), the successor can never be taken either and is declined with it - the same structural skip the
brief keeps, logged as `declining quest ...; skipping its steps`. Every other prerequisite failure stops.

Removed: `RestoreGivenUpQuests`, `EncodeGivenUpQuests`, `CountFatalGiveUps`, `MaybeLeaveFatalRoute`,
`ROUTE_LEAVE_GIVEUPS` / `Bot.Questing.RouteLeaveGiveUps`, `LedgerRowNote`; `character_bot_route.giveups` is
no longer written (column kept; the REPLACE writes `step_attempts` instead).
