-- Den of Nalorakk (2825): The Hoardmonger's bot gate gains the Food Offering urns. The gate is done on the server-only
-- map world state 921911 (The Hoardmonger awake) instead of 28803 (Offerings Acquired 6/6): the party gathers six
-- offerings, then places an offering in each urn (creature 245821, spellclick), and pulls after the boss wakes.
-- Mirrors `gate 241812 921911 1` of dungeon_guides/den-of-nalorakk.guide. Idempotent.
DELETE FROM bot_dungeon_gate WHERE map_id = 2825 AND boss_entry = 241812;
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',244941,NULL,NULL,921911,1,'Berry Bush (summons a Keen-Eyed Striker)');
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',245750,NULL,NULL,921911,1,'Berry Bush');
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',245638,NULL,NULL,921911,1,'Salmon Pool');
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',245698,NULL,NULL,921911,1,'Salmon Pool');
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',245716,NULL,NULL,921911,1,'Barrel of Apples (4 spawns inside the Barrel of Apples gameobjects)');
INSERT INTO bot_dungeon_gate (map_id,boss_entry,use_type,use_entry,gossip_menu_id,gossip_option_id,ws_id,ws_value,comment) VALUES (2825,241812,'creature',245821,NULL,NULL,921911,1,'Food Offering urns (6 spawns, spawned at Offerings Acquired 6/6)');
