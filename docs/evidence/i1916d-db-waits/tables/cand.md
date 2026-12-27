
## /home/accoleon/wowmidnight-runtime/i1916d-work/cand
open-world bots staged 78 | active in the play 74 | maps 6
  new, level 1: quests turned in 226 | levels gained 94.0 | deaths 6 | stopped 5
  higher levels: quests turned in 51 | levels gained 1.0 | deaths 22 | stopped 2
  stops of the Stopgora bots: ['18:39:57.801', '18:39:58.886', '18:39:59.921', '18:40:01.086', '18:40:02.119', '18:40:03.265']
  party members died 1 | routes loaded 0
lock:
  locked	2026-12-27 02:41:11.667202	42	153	153	153	733	0
  released	2026-12-27 02:41:16.677864

staging: database calls on the servers' threads (BOTPERF windows)

| timer | calls | longest ms | total ms | windows over 50 ms |
|---|--:|--:|--:|--:|

play: database calls on the servers' threads (BOTPERF windows)

| timer | calls | longest ms | total ms | windows over 50 ms |
|---|--:|--:|--:|--:|
| route_load | 78 | 7.4 | 134.4 | 0 |
| sync_db_bot_login | 35 | 0.3 | 4.5 | 0 |

| thread | cause | stalls | longest ms |
|---|---|--:|--:|
| map_update | waits for a processor (queued more than half) | 3 | 194 |
| map_update | work: not named | 1 | 203 |
| world_maps | work: not named | 4 | 203 |
| world_tick | waits for the slowest map | 4 | 204 |

rows with a synchronous database call or a route load:

MySQL recorder: 598 samples in the play, with a lock wait 5
   18:40:30 slow 13	668	waiting for handler commit	idle	COMMIT
   18:40:30 slow 14	465	waiting for handler commit	idle	COMMIT
   18:40:30 slow 15	379	waiting for handler commit	wait/io/table/sql/handler	NULL
   18:40:30 slow 16	201	waiting for handler commit	wait/io/table/sql/handler	NULL
   18:40:30 slow 17	386	waiting for handler commit	wait/io/table/sql/handler	NULL
   18:40:31 slow 10	275	waiting for handler commit	idle	COMMIT
   18:40:31 slow 11	273	waiting for handler commit	idle	COMMIT
   18:40:32 done 68	1398	0	NULL
   18:40:32 done 66	1665	0	COMMIT
   18:40:32 done 62	300	0	COMMIT
   18:40:32 done 69	1583	0	NULL
   18:40:32 done 67	1580	0	NULL
   18:40:32 done 63	298	0	COMMIT
   18:40:32 done 65	1870	0	COMMIT
   18:40:35 slow 14	2709	waiting for handler commit	wait/io/table/sql/handler	NULL
   18:40:35 slow 15	2867	waiting for handler commit	idle	COMMIT
   18:40:36 done 66	3059	0	NULL
   18:40:36 done 67	3216	0	COMMIT
   18:40:37 slow 17	554	update	wait/io/table/sql/handler,wait/io/file/innodb/innodb_data_file	INSERT INTO bot_enemy_spell_damage (entry, spell_id, difficulty, avg_damage, hits, avg_cast_damage, avg_cast_hits, avg_cast_ms, casts, avg_scaled, avg_cast_scal
   18:40:39 done 69	2383	0	INSERT INTO bot_enemy_spell_damage (entry, spell_id, difficulty, avg_damage, hits, avg_cast_damage, avg_cast_hits, avg_cast_ms, casts, avg_scaled, avg_cast_scal
   18:41:12 wait 17	483	REPLACE INTO character_bot_route (guid, guide_key, step, goal, step_attempts, step_played_s, fail_step, step_order, chained, giveups) VALUES (167, 'Leveling Gui	character_bot_route	X,REC_NOT_GAP	452	2026-12-27 02:41:11	1398	DO SLEEP(5)
   18:43:13 done 65	473	0	NULL
   18:43:13 done 68	250	0	COMMIT
   18:43:15 slow 16	272	waiting for handler commit	idle	COMMIT
   18:43:20 slow 13	1915	waiting for handler commit	wait/io/table/sql/handler	NULL
restart: rows that differ, before the stop -> stopped -> started
  goal: rows 153/153/157, changed by the stop 0, by the start 4
  history: rows 42566/42683/42686, changed by the stop 115, by the start 3
  level: rows 749/749/753, changed by the stop 0, by the start 4
  problems: rows 41991/41991/41993, changed by the stop 0, by the start 4
  roster: rows 153/153/157, changed by the stop 228, by the start 4
  rotation: rows 0/0/0, changed by the stop 0, by the start 0
  route: rows 153/153/153, changed by the stop 24, by the start 118
  seats: rows 0/0/0, changed by the stop 0, by the start 0
  stopped: rows 44/44/46, changed by the stop 0, by the start 2
   resumed elsewhere: 161 ['Leveling Guides\\\\Battle for Azeroth (10-70)\\\\Kul Tiras\\\\Tiragarde Sound (10-70)', '11', '6'] RestedXP Speed Leveling\bh) Tiragarde Sound Part 2 0
   resumed elsewhere: 163 ['Leveling Guides\\\\Battle for Azeroth (10-70)\\\\Kul Tiras\\\\Tiragarde Sound (10-70)', '11', '6'] RestedXP Speed Leveling\bh) Tiragarde Sound Part 2 0
  cursors resumed after the start at the stored guide and guide step: 37 | elsewhere: 2
  bot logins after the start: 101 | finder seats adopted: 0
