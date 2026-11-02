# item 803 - join fix (a2a13a123d) on slice-803

Root cause confirmed: a live Thug fighting the invoker fails BotTargetMgr.cpp Fightable (victim is another
player, !IsOurs). DoKill's IsFightable loop drops it, the unfiltered fallback (FindNearestOfEntries) finds it,
and ApproachUnfoughtObjective waits beside it silently (DiagStep, Bot.Questing.Debug off). The prior run's
`no living target` line is logged only after all 4 Thugs died.

Change: in the act phase (EventPhase 2) of the step's event, ScriptedEventActorEntries -> BotTargetHints::EventActors;
Fightable skips the victim rule only for those entries. Talk-phase join: another player with the quest
incomplete inside the event's areatrigger while the actors live = the invoker (the brief's IsSummon signal
cannot work: npc_westfall_lous_parting_thoughts_trigger summons the Thugs on JustAppeared and every reset).

Clean two-bot window (raw lines 1185-1411), deltas from the pre-stage baseline:
- `for quest 26232 started` +3 (want 1)
- `for quest 26232 already running` +2 (want 1; 1294 false positive, 1310 real)
- `turned in quest 26232` Gerrick +1, Barthilas +1 (want 1 each) - pass
- `ended without this bot's credit` +1 (want 0) - fail
- `attacking 'Thug'` both bots (1314-1329) - pass
- character_queststatus_rewarded 26232 for guid 22 and 23 (after saveall) - pass

Blocker (pre-existing, BotQuestMgr.cpp DoScriptedEvent AreaTrigger case, "no actor alive at the trigger; waiting"):
a bot that enters the trigger while the previous run's actors are dead (the script still holds the old invoker,
ignores the entry) waits inside, then logs `started` without sending anything - BotMgr::ReportAreaTriggers sends only
on entry. It never invokes the reset Thugs and gives up after 2 x 47 s. That same bot standing in the trigger
is what the talk-phase signal read as an invoker (1294).
