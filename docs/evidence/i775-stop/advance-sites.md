# Item 775 - every Advance / AdvancePastQuest / FailStep site in BotQuestMgr.cpp, with its verdict

Lines are `src/server/game/Bots/BotQuestMgr.cpp` at commit 1e62eff1ad. `advance` = the step is done,
satisfied, or a correct skip; `stop` = `FailStep` (relog retry once, then `bot_stopped` + logout) with the
stop reason in the `reason` column.

| line | function | site | verdict | reason / why it stays an advance |
|---|---|---|---|---|
| 4519 | UpdateBot | step-point gameobject use credited its quest (Death Gate) | advance | credited |
| 4708 | UpdateBot | died DEATH_GIVEUP_COUNT times with no progress (was: give up quest / "skipping it") | stop | `step_kills_bot` |
| 4745 | UpdateBot | kept entering a ground hazard (HazardAvoidCount >= 5) | advance | brief: the ground hazard stays an advance |
| 4802 | UpdateBot | `|invehicle` leg | advance | brief: `|invehicle` stays |
| 4820 | UpdateBot | `|only` condition false | advance | brief: `cond only=false` stays |
| 4862 | UpdateBot | quest in `GivenUpQuests` (now only quest_declined) skipped as a unit | advance | structural skip (QM:4891 consumer) |
| 4935 | UpdateBot | talk/target, no npc id, quest given, no gossip/TALKTO credit | stop | `talk_no_npc` (780's 254 `talk_unbound` rows) |
| 4942 | UpdateBot | talk/target, no npc id, no quest | stop | `talk_no_npc` |
| 4945 | UpdateBot | talk/target with an npc id: interaction NPC recorded | advance | the leg's job is done |
| 4952 | UpdateBot | `tip` line (no-op handler) | advance | text for the player; 0 tip rows on world maps in this import |
| 4956 | UpdateBot | no handler for the action | stop | `no_handler` (`fpath` now parses as goto, `ding` has DoDing) |
| (RefuseTargetAboveBot) | UpdateBot -> RefuseTargetAboveBot | target above the bot by > MaxTargetLevelDelta (was: give up / skip) | grind | `Grind`; ledger `step_target_too_high` + `level_grind` |
| 5210 | Grind | no killable mob within GrindRadius for 60 s | stop | `level_grind_failed` |
| 5298 | Grind | GrindBudget minutes spent | stop | `level_grind_failed` |
| 5317 | DoDing | `ding` row without ding_level | stop | `ding_no_level` |
| 5327 | DoDing | level >= N | advance | gate met (closes the grind's `level_grind` row) |
| 5446 | SkipSatisfiedSteps | satisfied step | advance | brief: satisfied steps stay |
| 5997 | AdvancePastQuest | the unit skip's loop (callers: 4861, 8095, 8117 only) | advance | structural only |
| 6279 | AbandonSpentStep | turn-in retries spent, ender never took it | stop | `DiagnoseTurnInFailure` reason (`turnin_*`, `reward_rejected`) |
| 6296 | AbandonSpentStep | objective/collect/complete/click budget spent in place | stop | `RecordObjectiveDefect` (`objective_unhandled` / `objective_no_credit`) |
| 6313 | AbandonSpentStep | travel budget spent, quest incomplete | stop | `objective_unreachable` |
| 6343 | AbandonSpentStep | travel budget spent on an accept | stop | `accept_unreached` |
| 6366 | AbandonSpentStep | any other spent budget (was: "timed out, skipping") | stop | the step entry's ledger key, else `step_timeout` / `travel_timeout` / `no_coordinate` |
| 6410 | MoveToResolved | no coordinate, but the step's credit landed | advance | credited; otherwise it waits (was: "no usable coordinate; skipping") |
| 6643 | DoGoto | goto coordinate unresolved | stop | `goto_unresolved` |
| 6651 | DoGoto | arrived | advance | done |
| 6721 | FinishTravelPlan | the step's travel plan landed | advance | done (travel code untouched) |
| 8014 | DoAccept | accept with no quest id (prose) | advance | brief: stays |
| 8024 | DoAccept | quest already in the log | advance | brief: stays |
| 8035 | DoAccept | no quest_template | stop | `quest_missing` |
| 8096 | DoAccept | prerequisite was itself declined (structural) | advance | structural decline of the successor ("declining quest ..."), see note |
| 8102 | DoAccept | prerequisite missing, no rewind possible (was: successor cascade) | stop | `prereq_missing` |
| 8118 | DoAccept | TakeQuestFailure::Structural | advance | `quest_declined` (correct skip) |
| 8123 | DoAccept | TakeQuestFailure::Other | stop | `not_takeable` |
| 8129 | DoAccept | TakeQuestFailure::Variant | advance | correct skip |
| 8144 | DoAccept | quest log full, nothing to drop | stop | `quest_log_full` |
| 8268 | DoAccept | accepted | advance | done |
| 8313 | DoAccept | gameobject starter refused, no item source | stop | `no_starter` |
| 8328 | DoAccept | item starter unusable | stop | `no_starter` |
| 8337 | DoAccept | no giver of any kind | stop | `no_starter` |
| 8345 | DoTurnIn | turn-in with no quest id (prose) | advance | same as the accept prose line |
| 8354 | DoTurnIn | quest not in log (NONE/REWARDED/FAILED) | advance | satisfied, or the turn-in of a variant/declined accept |
| 8383 | DoTurnIn | turned in (self/auto) | advance | done |
| 8449 | DoTurnIn | turned in at the ender | advance | done |
| 8478 | DoTurnIn | gameobject ender refused | stop | `no_ender` |
| 8487 | DoTurnIn | no ender id | stop | `no_ender` |
| 8948 | UseGameObjectQuestSource | turned in at gameobject | advance | done |
| 8982 | UseGameObjectQuestSource | accepted from gameobject | advance | done |
| 9014 | UseItemQuestSource | accepted from item | advance | done |
| 9717 | CreditGossipSelectObjective | gossip credited the objective | advance | credited |
| 9982 | DoKill | kill step's quest not in log (NONE/REWARDED/FAILED) | advance | satisfied / variant |
| 9990 | DoKill | quest complete | advance | done |
| 10017 | DoKill | no creature credits the remaining kill objective | stop | `kill_no_target` |
| 10126 | DoKill | interaction target is not objective/starter/ender | stop | `interaction_no_credit` |
| 10155 | DoKill | interaction credited, quest complete | advance | done |
| 10324 | DoHint | objective step's quest not active (NONE/COMPLETE/REWARDED) | advance | satisfied / variant |
| 10415 | DoHint | item objective has no drop source | stop | `no_drop_source` |
| 10798 | DoHint | nothing left to try (was: give up, unactionable) | stop | `objective_step_unactionable` |
| 10818 | DoHint | hint reached, remaining objective has no handler type | stop | `objective_unhandled` |
| 10825 | DoHint | hint reached, remaining objectives handled by later steps | advance | normal hint |
| 10839 | DoHome | hearth already bound here | advance | satisfied |
| 10892 | DoHome | no innkeeper near the home point | stop | `home_no_innkeeper` |
| 10913 | DoHome | bound (or the core refused the bind on an instance map) | advance | done |
| 10937 | DoClick | click names a gameobject with no template | stop | `click_no_gameobject` |
| 11027 | DoClick | clicked | advance | done |
| 11066 | DoUse | open interaction objective, quest item missing | stop | `quest_item_missing` |
| 11087 | DoUse | open interaction objective, no target in range, and the step group has an objective/collect/complete/kill step of the same quest | advance | hand-over: that step hunts the targets and has its own budget + stop (Human Starter 172 -> 26391/1) |
| 11109 | DoUse | open interaction objective, item carried, no hand-over step, no target at the step's point (walks there first) | stop | `use_no_target` |
| 11117 | DoUse | no open interaction objective / use with no quest | advance | nothing for the use to credit |
| 11130 | UseStepPointGameObject | step-point gameobject credited | advance | credited |
| 11357 | TryUseQuestItemOnObjective | item self-use already done on this step (unreachable target) | advance | the use was the deliverer |
| 11552 | RewindToQuestObjectives | ledger says the quest's steps are unactionable | stop | `objective_step_unactionable` |
| 11583 | RewindToQuestObjectives | REWINDS_BEFORE_GIVING_UP rewinds, no progress | stop | `objective_no_credit` / `objective_unhandled` |

Note on 8095: the brief removes the DoAccept successor cascade. One case of it is kept: when the blocking
prerequisite is in `GivenUpQuests` *as quest_declined* (an exclusive-group sibling or cooldown the core
refused), the successor can never be taken either and is declined with it - the same structural skip the
brief keeps, logged as `declining quest ...; skipping its steps`. Every other prerequisite failure stops.

Removed: `RestoreGivenUpQuests`, `EncodeGivenUpQuests`, `CountFatalGiveUps`, `MaybeLeaveFatalRoute`,
`ROUTE_LEAVE_GIVEUPS` / `Bot.Questing.RouteLeaveGiveUps`, `LedgerRowNote`; `character_bot_route.giveups` is
no longer written (column kept; the REPLACE writes `step_attempts` instead).
