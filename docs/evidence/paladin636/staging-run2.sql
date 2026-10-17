-- item 636 run 2 staging (slice DBs only, Andra offline). Andra stands at 7843.76,-7918.11,308.233 (map 530).
-- characters:
--   UPDATE characters SET primarySpecialization=66 WHERE guid=4;
--   INSERT IGNORE INTO character_spell (guid,spell,active,disabled) VALUES (4,204019,1,0);
-- world (FINAL, map 0 Stormwind): 99300001 golem (-8740,345), 99300002 dummy (-8738,350) 5 yd left, 99300003 dummy (-8738,333) 12 yd right, z 101.2; run first at map 530 (below) was abandoned: terrace Z-snapping.
DELETE FROM creature WHERE guid IN (99300001,99300002,99300003);
INSERT INTO creature (guid,id,map,spawnDifficulties,position_x,position_y,position_z,orientation,spawntimesecs,MovementType) VALUES
(99300001,36,530,'0',7841.76,-7918.11,308.233,0,30,0),
(99300002,87318,530,'0',7843.76,-7913.11,308.233,0,30,0),
(99300003,87318,530,'0',7843.76,-7930.11,308.233,0,30,0);
UPDATE creature_template_difficulty SET HealthModifier=3000 WHERE Entry=36;
