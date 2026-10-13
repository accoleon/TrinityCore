# item 480 - turn-in that is never accepted

Code: BotQuestMgr.cpp `MAX_TURNIN_TRIES = 3`; `DiagnoseTurnInFailure` (before PROBLEM_NO_ENDER's neighbours, ~l.1530);
AbandonSpentStep TurnIn/COMPLETE branch: after 3 tries diagnose -> RecordProblem -> State::GivenUpQuests -> AdvancePastQuest.
RewindToUnfinishedQuest now skips quests in GivenUpQuests (so no requeue after the give-up).
Reasons (order): turnin_ender_not_spawned, turnin_ender_phase, turnin_ender_dead, turnin_ender_away (distance in detail), turnin_rejected.
Diagnosis uses the bot's position as the step point (it has walked there), 10 yd interact, 150 yd search.

## Test (slice turnin480)
Furybot on Redridge, step 8 = turnin of 26365, quest forced COMPLETE in character_queststatus, creature_questender
(41324 -> 26365) inserted in the slice world DB (entry 41324 has no creature spawn = the Hadrian shape of 25812).
Bot.Questing.TurnInTimeout=3 in the slice conf.

Bots.log:
    retrying turn-in of quest 26365 (attempt 1) / (attempt 2) / (attempt 3)
    Quest defect (quest 26365, reason turnin_ender_not_spawned ...): creature enders 41324, gameobject enders none; bot phases 0 map 0
    Bot 'Furybot' giving up on quest 26365 for this route (turn-in not accepted after 3 tries): the ledger row is 'turnin_ender_not_spawned'; moving past its steps
No `requeueing unfinished quest 26365` after it.
SQL: quest_id 26365, reason turnin_ender_not_spawned, occurrences 1.

## Not done
Phase/dead/away/rejected paths not exercised live. 27826 (ender 46654) not run (time cap). The "detail" omits nothing but the
GO-ender case is only checked via spawn data.

## Fix-up (review)
DiagnoseTurnInFailure now also searches GO enders (FindNearestGameObject 150 yd -> away/rejected) and checks the nearest
spawn's respawn timer (Map::GetCreatureRespawnTime / GetGORespawnTime) before `phase`: pending -> turnin_ender_dead with seconds in detail.
Dead case staged: ender 464 (spawn 334557) for 26365, `respawn` row (type 0, +24h) in the slice characters DB, bot placed 40 yd away:
    Quest defect (quest 26365, reason turnin_ender_dead ...): creature enders 464 ...; 1 spawn(s), nearest entry 464 spawn 334557 40 yd, spawn phaseId 0; nearest spawn respawns in 86377 s
    SQL: 26365 turnin_ender_dead 1
Same ender with the bot far away gave turnin_ender_away (1164 yd, "spawn farther than 150 yd"). Not-spawned (41324) re-confirmed before the change set was rebuilt
only for the prior build; GO-ender path compiled but not run live.
