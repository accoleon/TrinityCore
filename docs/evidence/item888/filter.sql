-- Filters applied to the stefalwow delta (world_d = rows new or changed vs our world, VerifiedBuild ignored;
-- world_g = our rows stefalwow deletes) before the migration is dumped from it.
-- 1. quest_objectives: only VerifiedBuild plus a column-shifted ConditionalAmount (stefalwow's column list does not match our schema).
DELETE FROM world_d.quest_objectives;
-- 2. item 877 scope (40077 demons, the 40077 scene/gossip): not ported.
DELETE FROM world_d.creature_template WHERE entry IN (98482,98483,98484,98486,98497);
DELETE FROM world_d.creature_template_difficulty WHERE Entry IN (98482,98483,98484,98486,98497);
DELETE FROM world_d.creature_template_addon WHERE entry IN (98482,98483,98484,98486,98497);
DELETE FROM world_d.smart_scripts WHERE entryorguid IN (98482,98483,98484,98486,98497);
DELETE FROM world_d.scene_template WHERE SceneId = 1116;
DELETE FROM world_d.creature_template_gossip WHERE CreatureID = 93011;
-- 3. defect 1: the 39663 fly-off/despawn chain of the shared Foothold Kayn/Kor'vas/Cyana/Allari and Izal's SetData talk.
DELETE FROM world_d.smart_scripts WHERE entryorguid = 93127 AND source_type = 0 AND id BETWEEN 11 AND 19;
DELETE FROM world_d.smart_scripts WHERE entryorguid IN (96420,96655,99045,96653) AND source_type = 0;
-- 4. defect 10: no always-visible guesses on existing spawns (195 TDB rows, incl. the 5310/5311/5077/5084 phase copies).
DELETE d FROM world_d.creature d JOIN world.creature w USING(guid) WHERE w.id = d.id;
DELETE d FROM world_d.gameobject d JOIN world.gameobject w USING(guid) WHERE w.id = d.id;
-- 5. our rows stefalwow deletes: keep the map-1594 gameobjects in its GO range, the difficulty-1 rows, our 95226 loot rows.
DELETE FROM world_g.gameobject;
DELETE FROM world_g.creature_template_difficulty;
DELETE FROM world_g.creature_loot_template;
-- 6. Fel Hammer spiders: the swarm summons at their positions (C++); the shared spawns are not ported (defect 9).
DELETE FROM world_d.creature WHERE id IN (100333,100334) AND map = 1481;
-- 7. duplicates of our spawns (our Fel Hammer 70707264-326, our Izal 70033074, our tome 70707071): keep ours.
DELETE d FROM world_d.creature d JOIN world.creature w ON w.id=d.id AND w.map=d.map AND w.guid<>d.guid
  AND ROUND(w.position_x)=ROUND(d.position_x) AND ROUND(w.position_y)=ROUND(d.position_y) AND ROUND(w.position_z)=ROUND(d.position_z)
  WHERE w.guid NOT IN (SELECT guid FROM world_g.creature);
DELETE d FROM world_d.gameobject d JOIN world.gameobject w ON w.id=d.id AND w.map=d.map AND w.guid<>d.guid
  AND ROUND(w.position_x)=ROUND(d.position_x) AND ROUND(w.position_y)=ROUND(d.position_y);
DELETE FROM world_d.creature_addon WHERE guid NOT IN (SELECT guid FROM world_d.creature);
DELETE FROM world_d.gameobject_addon WHERE guid NOT IN (SELECT guid FROM world_d.gameobject);
DELETE FROM world_d.spawn_tracking WHERE (SpawnType=0 AND SpawnId NOT IN (SELECT guid FROM world_d.creature)) OR (SpawnType=1 AND SpawnId NOT IN (SELECT guid FROM world_d.gameobject));
DELETE FROM world_d.spawn_tracking_state WHERE (SpawnType=0 AND SpawnId NOT IN (SELECT guid FROM world_d.creature)) OR (SpawnType=1 AND SpawnId NOT IN (SELECT guid FROM world_d.gameobject));
-- 8. defect 10: the new spawns' always-visible flag. Every non-cosmetic Mardum phase (5310/5311 area 7741 during 40077,
--    5084/5077 area 7754, 102 area 7749 after 38728) is a state these spawns are not part of; elsewhere the player's
--    Mardum phases are cosmetic (Phase.db2 flag 0x10) and phase-0 spawns are seen without the flag.
UPDATE world_d.creature SET phaseUseFlags = 0 WHERE phaseUseFlags = 1;
UPDATE world_d.gameobject SET phaseUseFlags = 0 WHERE phaseUseFlags = 1;
-- 9. guid remap: stefalwow's creature 70032949+N -> 70708000+N, 70064292+N -> 70708400+N; GO 70004527+N -> 70708000+N
--    (its GO range holds upstream map-1594 rows on our tip), 70012795+N -> 70708100+N.
UPDATE world_d.creature SET guid = guid - 70032949 + 70708000 WHERE guid BETWEEN 70032949 AND 70033280;
UPDATE world_d.creature SET guid = guid - 70064292 + 70708400 WHERE guid BETWEEN 70064292 AND 70064301;
UPDATE world_d.creature_addon SET guid = guid - 70032949 + 70708000 WHERE guid BETWEEN 70032949 AND 70033280;
UPDATE world_d.creature_addon SET guid = guid - 70064292 + 70708400 WHERE guid BETWEEN 70064292 AND 70064301;
UPDATE world_d.gameobject SET guid = guid - 70004527 + 70708000 WHERE guid BETWEEN 70004527 AND 70004586;
UPDATE world_d.gameobject SET guid = guid - 70012795 + 70708100 WHERE guid BETWEEN 70012795 AND 70012809;
UPDATE world_d.gameobject_addon SET guid = guid - 70004527 + 70708000 WHERE guid BETWEEN 70004527 AND 70004586;
UPDATE world_d.gameobject_addon SET guid = guid - 70012795 + 70708100 WHERE guid BETWEEN 70012795 AND 70012809;
UPDATE world_d.spawn_tracking SET SpawnId = SpawnId - 70032949 + 70708000 WHERE SpawnType=0 AND SpawnId BETWEEN 70032949 AND 70033280;
UPDATE world_d.spawn_tracking SET SpawnId = SpawnId - 70064292 + 70708400 WHERE SpawnType=0 AND SpawnId BETWEEN 70064292 AND 70064301;
UPDATE world_d.spawn_tracking SET SpawnId = SpawnId - 70004527 + 70708000 WHERE SpawnType=1 AND SpawnId BETWEEN 70004527 AND 70004586;
UPDATE world_d.spawn_tracking SET SpawnId = SpawnId - 70012795 + 70708100 WHERE SpawnType=1 AND SpawnId BETWEEN 70012795 AND 70012809;
UPDATE world_d.spawn_tracking_state SET SpawnId = SpawnId - 70032949 + 70708000 WHERE SpawnType=0 AND SpawnId BETWEEN 70032949 AND 70033280;
UPDATE world_d.spawn_tracking_state SET SpawnId = SpawnId - 70064292 + 70708400 WHERE SpawnType=0 AND SpawnId BETWEEN 70064292 AND 70064301;
UPDATE world_d.spawn_tracking_state SET SpawnId = SpawnId - 70004527 + 70708000 WHERE SpawnType=1 AND SpawnId BETWEEN 70004527 AND 70004586;
UPDATE world_d.spawn_tracking_state SET SpawnId = SpawnId - 70012795 + 70708100 WHERE SpawnType=1 AND SpawnId BETWEEN 70012795 AND 70012809;
