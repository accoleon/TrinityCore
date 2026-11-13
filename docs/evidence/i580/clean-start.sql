-- Clean start before each phase, run with the worldserver STOPPED (task ## Staging):
-- every roster bot at level 40, no bot in a group or in the finder, none saved inside a soak dungeon map.
UPDATE characters c JOIN character_bot_roster r ON r.guid = c.guid SET c.level = 40, c.xp = 0;
DELETE gm FROM group_member gm JOIN `groups` g ON g.guid = gm.guid
  WHERE g.guid IN (SELECT guid FROM (SELECT DISTINCT m.guid FROM group_member m JOIN character_bot_roster r ON r.guid = m.memberGuid) x);
DELETE g FROM `groups` g LEFT JOIN group_member gm ON gm.guid = g.guid WHERE gm.guid IS NULL;
DELETE l FROM lfg_data l JOIN character_bot_roster r ON r.guid = l.guid;
DELETE il FROM character_instance_lock il JOIN character_bot_roster r ON r.guid = il.guid;
UPDATE characters c JOIN character_bot_roster r ON r.guid = c.guid JOIN character_homebind h ON h.guid = c.guid
  SET c.map = h.mapId, c.zone = h.zoneId, c.position_x = h.posX, c.position_y = h.posY, c.position_z = h.posZ, c.instance_id = 0
  WHERE c.map IN (2520, 2521, 1477, 1458);
SELECT 'level40', COUNT(*) FROM characters c JOIN character_bot_roster r ON r.guid = c.guid WHERE c.level = 40;
SELECT 'bot_group_members', COUNT(*) FROM group_member m JOIN character_bot_roster r ON r.guid = m.memberGuid;
SELECT 'bots_in_soak_maps', COUNT(*) FROM characters c JOIN character_bot_roster r ON r.guid = c.guid WHERE c.map IN (2520, 2521, 1477, 1458);
SELECT 'bot_lfg_data', COUNT(*) FROM lfg_data l JOIN character_bot_roster r ON r.guid = l.guid;
