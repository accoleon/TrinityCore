-- Run 13 (slice i1385q): run 12 set; this clone created the pool bots Maddox (paladin, guid 91), Layton (hunter, 92), Elroy (rogue, 93) in place of run 12 Benes, Gregory, Maddox (a Benes in this clone is a guid 97 monk, outside the set).
-- Run 12 (slice i1385p): run 11 set; this clone created the pool bots Maddox (paladin), Layton (hunter), Elroy (rogue) at guids 91-93 in place of run 11 Maddox, Shal, Raiford.
-- Run 11 (slice i1385m): run 10 set; this clone created the pool bots Maddox (paladin), Layton (hunter), Elroy (rogue) at guids 91-93 in place of run 10's Elgar, Jesse, Layton.
-- Run 9: run 8's set; guid 91 and 92 (run 8's Manadar, Bailby) are Artim and Daelin in this clone, run 8's rogue guid 93 does not exist here: Waylen (guid 16, Frost mage; the clone's rogue Graham shares a game account with Anders) stands in for Vale.
-- Run 8 set: run 6's 26 bots (Anson, Justus, Daniel are guids 93, 91, 92, named Waylen, Artim, Daelin in this slice).
-- Re-stage before the evidence boot (slice DB only, the 26 bots offline): the route cursors the earlier boots
-- gave them are dropped again, so each login selects (and the selection hands the level-90 ones to raiding).
USE characters;
SET @set := 'Phillip,Agdem,Yves,Sarsam,Halsey,Fanley,Kevyn,Jayson,Hrwarr,Hrdruid,Zenet,Kozal,Wgwarr,Wghunt,Wgdruid,Wgmage,Anders,Argyll,Joel,Gunnar,Korban,Elrond,Keelor,Elroy,Maddox,Layton';
DELETE r FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
-- A raid finder kill on an earlier boot leaves the raid's weekly lockout (character_instance_lock, the instance row):
-- the next raid would enter that instance with Nek'zali already dead, so the staged bots' map 3004 lockouts go.
DELETE l FROM character_instance_lock l JOIN characters c ON c.guid = l.guid WHERE l.mapId = 3004 AND FIND_IN_SET(c.name, @set);
DELETE i FROM instance i WHERE NOT EXISTS (SELECT 1 FROM character_instance_lock l WHERE l.instanceId = i.instanceId);
-- An attempt that did not finish the wing leaves the raid finder group (groups, group_member, lfg_data) and the
-- seats' spec restore rows: the next boot would log the bots back into that group instead of queueing a fresh raid.
DELETE l FROM lfg_data l WHERE l.guid IN (SELECT gm.guid FROM group_member gm JOIN characters c ON c.guid = gm.memberGuid WHERE FIND_IN_SET(c.name, @set));
DELETE g FROM `groups` g WHERE g.guid IN (SELECT gm.guid FROM group_member gm JOIN characters c ON c.guid = gm.memberGuid WHERE FIND_IN_SET(c.name, @set));
DELETE gm FROM group_member gm WHERE NOT EXISTS (SELECT 1 FROM `groups` g WHERE g.guid = gm.guid);
DELETE s FROM bot_lfg_seat_restore s JOIN characters c ON c.guid = s.guid WHERE FIND_IN_SET(c.name, @set);
SELECT g.goal, COUNT(*) AS bots, SUM(c.online) AS online, MIN(c.level), MAX(c.level) FROM characters c JOIN character_bot_goal g ON g.guid = c.guid WHERE FIND_IN_SET(c.name, @set) GROUP BY g.goal;
SELECT COUNT(*) AS cursors_left FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
SELECT COUNT(*) AS seats FROM bot_lfg_seat_restore;
SELECT COUNT(*) AS raid_locks FROM character_instance_lock l JOIN characters c ON c.guid = l.guid WHERE l.mapId = 3004 AND FIND_IN_SET(c.name, @set);
SELECT COUNT(*) AS grouped FROM group_member gm JOIN characters c ON c.guid = gm.memberGuid WHERE FIND_IN_SET(c.name, @set);
