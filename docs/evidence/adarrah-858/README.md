# item 858 slice evidence (events table of bots-events.sqlite, guid 18 Jayson)
4693|Guide.quest.turned_in|{"step":5,"quest":28558,"quest_level":30,"to":"npc","entry":44833,"xp":525,"reward_item":0}
4700|Guide.quest.accepted|{"step":7,"quest":27003,"quest_level":30,"from":"npc","entry":44833,"giver_guid":"Creature-0-1-1-0-44833-000000023B"}
z measured: 44833 vmap 8.88 (nearest spawn 9.00); 46873 vmap 13.64 (spawn-scout 13.24, 48028 13.33)
updates: 2026_11_12_01_world_adarrah_uldum_intro_spawns.sql RELEASED; creature count 2; DBErrors 0; bot_guide_step_defect 0 (baseline 6)
note: first Jayson run before a worldserver restart still skipped steps 4-7 (defects loaded at boot); events 4359-4386 are those. After restart: 4693/4700.
