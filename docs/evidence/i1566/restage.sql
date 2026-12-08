-- Item 1566 copy of the item 1385 staging, names substituted with this slice pool's own bots (Aimery->Keelor, Chom->Alonsus,
-- Clinton->Vpdkrune, Franklin->Elgar, Keltis->Vpdkrunf, Enseth->Jaaron; Gage, Graham and Ecthis share a game account
-- with Anders or Joel, so they can never be online beside them); Phillip is the level-89 control.
-- Re-stage before the evidence boot (slice DB only, the 26 bots offline): the route cursors the earlier boots
-- gave them are dropped again, so each login selects (and the selection hands the level-90 ones to raiding).
USE characters;
SET @set := 'Phillip,Agdem,Yves,Sarsam,Halsey,Fanley,Kevyn,Jayson,Hrwarr,Hrdruid,Zenet,Kozal,Wgwarr,Wghunt,Wgdruid,Wgmage,Anders,Argyll,Joel,Gunnar,Keelor,Alonsus,Vpdkrune,Elgar,Vpdkrunf,Jaaron';
DELETE r FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
-- A raid finder kill on an earlier boot leaves the raid's weekly lockout (character_instance_lock, the instance row):
-- the next raid would enter that instance with Nek'zali already dead, so the staged bots' map 3004 lockouts go.
DELETE l FROM character_instance_lock l JOIN characters c ON c.guid = l.guid WHERE l.mapId = 3004 AND FIND_IN_SET(c.name, @set);
DELETE i FROM instance i WHERE NOT EXISTS (SELECT 1 FROM character_instance_lock l WHERE l.instanceId = i.instanceId);
SELECT g.goal, COUNT(*) AS bots, SUM(c.online) AS online, MIN(c.level), MAX(c.level) FROM characters c JOIN character_bot_goal g ON g.guid = c.guid WHERE FIND_IN_SET(c.name, @set) GROUP BY g.goal;
SELECT COUNT(*) AS cursors_left FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
SELECT COUNT(*) AS seats FROM bot_lfg_seat_restore;
SELECT COUNT(*) AS raid_locks FROM character_instance_lock l JOIN characters c ON c.guid = l.guid WHERE l.mapId = 3004 AND FIND_IN_SET(c.name, @set);
SELECT COUNT(*) AS grouped FROM group_member gm JOIN characters c ON c.guid = gm.memberGuid WHERE FIND_IN_SET(c.name, @set);
