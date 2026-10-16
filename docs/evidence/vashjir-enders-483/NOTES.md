# Item 483 - Vashj'ir quest enders spawned
Migration: sql/updates/world/master/2026_10_16_02_world_vashjir_quest_enders.sql (tree stream; the slice tree has no local_sql_fixes/).
GUIDs 99275068/69/70 (band max was 99275067) -> 39881 / 41324 / 41600, map 0, PhaseId 0, coords from spawn-scout. Guarded by NOT EXISTS on id. Applied via the updater (updates row present); creature counts 1,1,1.

## Turn-ins (bot Furybot guid 7, lvl 43, GM-staged)
Console has no .quest add, so staging = bot parked, character_bot_route set to the Vashj'ir guide + step, a character_queststatus row status=1 (complete) inserted, then bots teleport to the ender and bots login.
Guide step numbers are the bot's 874-step indices (169 / 452 / 868 for 25812 / 25540 / 26181), NOT bot_guide_step.step_order (75/190/367 got skipped as already satisfied).
Gotcha: a bot resumed away from the ender takes a taxi / wanders (drowned once); teleporting the parked bot before login worked for 26181.
Log lines (Bots.log):
INFO Bot 'Furybot' turned in quest 25812 (quest level 43, bot level 43, 4400 xp)
INFO Bot 'Furybot' turned in quest 25540 (quest level 43, bot level 43, 5850 xp)
INFO Bot 'Furybot' turned in quest 26181 (quest level 43, bot level 43, 1450 xp)
character_queststatus_rewarded for guid 7: quest 25540 25812 26181 
Ledger: the turnin_ender_not_spawned rows are the template's old ones (last_seen 2026-10-14, occurrences unchanged): quest_id	occurrences	last_seen;25540	2	2026-10-14 08:01:54;25812	2	2026-10-14 04:37:26;26181	2	2026-10-14 16:46:01;
Left: main session sets fixed=1 + proof after promote.
