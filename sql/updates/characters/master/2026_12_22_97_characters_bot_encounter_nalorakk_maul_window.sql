-- Nalorakk 246404: Echoing Maul 1242860 is a raid damage window, so the cooldown plan meets the Onslaught after it with the health the Maul leaves.
DELETE FROM `bot_encounter_raid_cooldown` WHERE `dungeon_encounter_id` = 3209 AND `idx` = 1;
INSERT INTO `bot_encounter_raid_cooldown` (dungeon_encounter_id,idx,cast_spell,from_ms,to_ms,comment) VALUES (3209,1,1242860,0,1000,'Echoing Maul: one heavy hit on each of the three marked members as the 4 s cast ends; the Onslaught 8 s after its start meets the party they leave behind');
