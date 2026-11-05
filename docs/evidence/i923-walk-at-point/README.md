# item 923 - WalkToTarget at the point: Gnome Starter step 2 (quest 27670)

Fix: commit ee34395d8b (WalkToTarget notes arrival and returns when within BOT_ARRIVE_RANGE).
Running binary: `TrinityCore rev. 9a9927c75952+` - built from the working tree holding exactly this
diff before it was committed (ee34395d8b's parent is 9a9927c759).

Oracle (before the bot ran; guides imported from live after the schema race on `new`):
    observe slice-i923 db "SELECT guide, step_order, quest_id, objective_index, action, npc_id ... WHERE quest_id=27670 AND action='kill'"
    Leveling Guides\\Starter Guides\\Gnome Starter	2	27670	1	kill	46363	6 Crazed Leper Gnome	NULL
    observe slice-i923 db --database world "SELECT entry, name, KillCredit1, spawns(46363), spawns(46391) ... entry=46391"
    46391	Crazed Leper Gnome	46363	40	0

Bot: `.bots create random 7 1 0` -> Brack (Player-1-0000002A), `.bots mode Brack staged`; no teleport.
Telemetry (`telemetry slice-i923 timeline Brack`, times PST):
    11-05 13:39:53.196  Pool.login.attached
    11-05 13:39:53.919  Guide.step.open  step 2 kill quest 27670 npc_id 46363
    11-05 13:40:40.251  Guide.quest.objective  from 5 to 6 required 6
    11-05 13:40:40.251  Guide.quest.objectives_done  {"step":2,"quest":27670}   (47 s after login)
(b) `logs --log Bots.log --since-boot --match count --grep 'objective_unreachable.*27670'` -> 0
(c) `arrived - the walk charged` lines since boot: 0 (none for any bot), `travel budget of .* spent at step 2`: 0.
    Bot.Questing.Debug = 1 was on (the step's `objective progress N` debug lines print).
    Note: the bot always had a 46363 in reach, so the at-the-point branch the fix adds was not observably
    exercised in this run; (c) holds vacuously.

acceptance.check: `observe slice-i923 check --since-boot .../acceptance.check` -> 6 passed, 0 failed.
