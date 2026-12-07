-- Re-stage before the evidence boot (slice DB only, the 26 bots offline): the route cursors the earlier boots
-- gave them are dropped again, so each login selects (and the selection hands the level-90 ones to raiding).
USE characters;
SET @set := 'Phillip,Agdem,Yves,Sarsam,Halsey,Fanley,Kevyn,Jayson,Hrwarr,Hrdruid,Zenet,Kozal,Wgwarr,Wghunt,Wgdruid,Wgmage,Anders,Argyll,Joel,Gunnar,Aimery,Chom,Clinton,Franklin,Keltis,Enseth';
DELETE r FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
SELECT g.goal, COUNT(*) AS bots, SUM(c.online) AS online, MIN(c.level), MAX(c.level) FROM characters c JOIN character_bot_goal g ON g.guid = c.guid WHERE FIND_IN_SET(c.name, @set) GROUP BY g.goal;
SELECT COUNT(*) AS cursors_left FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
SELECT COUNT(*) AS seats FROM bot_lfg_seat_restore;
SELECT COUNT(*) AS grouped FROM group_member gm JOIN characters c ON c.guid = gm.memberGuid WHERE FIND_IN_SET(c.name, @set);
