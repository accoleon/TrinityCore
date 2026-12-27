
## /home/accoleon/wowmidnight-runtime/i1916d-work/base
open-world bots staged 78 | active in the play 74 | maps 6
  new, level 1: quests turned in 241 | levels gained 94.0 | deaths 15 | stopped 8
  higher levels: quests turned in 64 | levels gained 1.0 | deaths 8 | stopped 2
  stops of the Stopgora bots: ['17:57:51.668', '17:57:52.756', '17:57:53.862', '17:57:54.935', '17:57:56.099', '17:57:57.218']
  party members died 0 | routes loaded 1
lock:
  locked	2026-12-27 01:59:05.483687	44	153	153	153	733	0
  released	2026-12-27 01:59:10.484692

staging: database calls on the servers' threads (BOTPERF windows)

| timer | calls | longest ms | total ms | windows over 50 ms |
|---|--:|--:|--:|--:|
| route_load | 10 | 13.5 | 72.1 | 0 |
| sync_db_bot_login | 15 | 1.6 | 10.9 | 0 |
| sync_db_direct_write | 18 | 0.7 | 7.5 | 0 |
| sync_db_level_history | 30 | 0.5 | 5.5 | 0 |
| sync_db_once_index | 3 | 44.0 | 65.9 | 0 |
| sync_db_roster | 78 | 3.8 | 52.1 | 0 |
| sync_db_route_deaths | 32 | 8.0 | 118.0 | 0 |
| sync_db_route_history | 32 | 50.0 | 210.1 | 1 |

play: database calls on the servers' threads (BOTPERF windows)

| timer | calls | longest ms | total ms | windows over 50 ms |
|---|--:|--:|--:|--:|
| route_load | 79 | 26.4 | 228.3 | 0 |
| sync_db_bot_account | 3 | 0.7 | 1.3 | 0 |
| sync_db_bot_login | 148 | 1.5 | 38.0 | 0 |
| sync_db_direct_write | 243 | 3.0 | 51.0 | 0 |
| sync_db_level_history | 72 | 2.7 | 19.3 | 0 |
| sync_db_roster | 19 | 2.6 | 20.3 | 0 |
| sync_db_route_deaths | 113 | 1.9 | 21.6 | 0 |
| sync_db_route_history | 113 | 4.9 | 51.7 | 0 |

| thread | cause | stalls | longest ms |
|---|---|--:|--:|
| map_update | waits for a processor (queued more than half) | 4 | 203 |
| world_maps | work: not named | 5 | 203 |
| world_tick | waits for the slowest map | 5 | 204 |

rows with a synchronous database call or a route load:

MySQL recorder: 597 samples in the play, with a lock wait 5
   17:53:21 done 65	138	0	NULL
   17:54:00 slow 13	458	waiting for handler commit	wait/io/table/sql/handler	NULL
   17:54:00 slow 14	460	waiting for handler commit	wait/io/table/sql/handler	NULL
   17:54:00 slow 15	683	waiting for handler commit	idle	COMMIT
   17:54:00 slow 16	308	waiting for handler commit	wait/io/table/sql/handler	NULL
   17:54:01 done 63	573	0	COMMIT
   17:54:01 done 68	1654	0	NULL
   17:54:01 done 67	2029	0	COMMIT
   17:54:01 done 66	1806	0	NULL
   17:54:01 done 62	575	0	COMMIT
   17:54:02 slow 10	806	waiting for handler commit	idle	COMMIT
   17:54:02 slow 11	818	waiting for handler commit	idle	COMMIT
   17:54:02 slow 15	1000	waiting for handler commit	wait/io/table/sql/handler	NULL
   17:54:05 wait 11	486	REPLACE INTO account_bank_coinage (battlenetAccountId, coinage) VALUES (2, 0)	account_bank_coinage	X,REC_NOT_GAP	10	2026-12-27 01:54:05	224	INSERT INTO battlenet_item_appearances (battlenetAccountId, blobIndex, appearanceMask) VALUES (2, 541, 4096) ON DUPLICATE KEY UPDATE appearanceMask = appearance
   17:54:05 done 67	3785	0	NULL
   17:54:06 done 580	832	0	SHOW ENGINE INNODB STATUS
   17:54:06 done 65	861	0	COMMIT
   17:54:06 done 68	857	0	COMMIT
   17:54:08 slow 14	1091	waiting for handler commit	idle	COMMIT
   17:54:08 slow 16	1043	waiting for handler commit	idle	COMMIT
   17:54:09 done 66	1360	0	COMMIT
   17:59:06 wait 15	1543	REPLACE INTO character_bot_route (guid, guide_key, step, goal, step_attempts, step_played_s, fail_step, step_order, chained, giveups) VALUES (157, 'Leveling Gui	character_bot_route	X,REC_NOT_GAP	624	2026-12-27 01:59:05	1400	DO SLEEP(5)
   17:59:06 wait 14	543	REPLACE INTO character_bot_route (guid, guide_key, step, goal, step_attempts, step_played_s, fail_step, step_order, chained, giveups) VALUES (99, 'RestedXP Midn	character_bot_route	X,REC_NOT_GAP	624	2026-12-27 01:59:05	1400	DO SLEEP(5)
   17:59:06 wait 16	543	REPLACE INTO character_bot_route (guid, guide_key, step, goal, step_attempts, step_played_s, fail_step, step_order, chained, giveups) VALUES (167, 'Leveling Gui	character_bot_route	X,REC_NOT_GAP	624	2026-12-27 01:59:05	1400	DO SLEEP(5)
   17:59:06 wait 13	543	REPLACE INTO bot_level_history (guid, level, played_s, reached_at, name) VALUES (99, 4, 449, NOW(), 'Questoraal')	bot_level_history	X,GAP,INSERT_INTENTION	624	2026-12-27 01:59:05	1400	DO SLEEP(5)
   18:00:58 slow 13	987	waiting for handler commit	idle	COMMIT
restart: rows that differ, before the stop -> stopped -> started
  goal: rows 153/153/153, changed by the stop 0, by the start 0
  history: rows 42567/42683/42685, changed by the stop 114, by the start 2
  level: rows 749/749/750, changed by the stop 0, by the start 1
  problems: rows 41993/41993/41994, changed by the stop 0, by the start 3
  roster: rows 153/153/153, changed by the stop 226, by the start 0
  rotation: rows 0/0/0, changed by the stop 0, by the start 0
  route: rows 153/153/153, changed by the stop 14, by the start 108
  seats: rows 0/0/0, changed by the stop 0, by the start 0
  stopped: rows 48/48/50, changed by the stop 0, by the start 2
   resumed elsewhere: 161 ['Leveling Guides\\\\Battle for Azeroth (10-70)\\\\Kul Tiras\\\\Tiragarde Sound (10-70)', '11', '6'] RestedXP Speed Leveling\bh) Tiragarde Sound Part 2 0
   resumed elsewhere: 163 ['Leveling Guides\\\\Battle for Azeroth (10-70)\\\\Kul Tiras\\\\Tiragarde Sound (10-70)', '11', '6'] RestedXP Speed Leveling\bh) Tiragarde Sound Part 2 0
  cursors resumed after the start at the stored guide and guide step: 36 | elsewhere: 2
  bot logins after the start: 93 | finder seats adopted: 0
