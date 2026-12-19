# i1914a reload growth check
Races = 1, Classes = 1 2 3 4 5 7 8 9 10 11 12 13, Min = Max = 300 at boot (roster held 800 enabled of 816), then `.reload config` to 1000 at 14:04:48 PST.
- 1000 enabled by 14:05:31 (43 s); 200 bots created in 41.8 s (4.8/s), 199 attached (last attach 64 s after the reload), class 6 created: 0.
- name_race: 3 -> 95, 4 -> 105 (all 200 borrowed: the Human pool was already used by the roster).
- create_failed: owned_by_other_account x11, character_commit x1 (retried by later passes).
- server info Update time diff: 1 before; 52, 3418, 264, 208 during the reload (growth and ~500 bot logins overlap).
- Online stays ~830 of 1000 enabled: guide step logouts (route_stopped/step_stopped/step_relog), not this item.
Query: sqlite3 -readonly logs/worldserver/bots-events.sqlite "select ... from event where subsystem='Pool' and feature='roster' and type='created'" (run_id 5).
