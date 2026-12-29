-- The riding lessons of the Norwington Estate: Beginner Equitation (48004), Show Me What You've Got (48939), Best In Show (49036).
-- Cooper's ride and its abilities are not in the data: a click on Cooper counts as mounting him, the gnoll targets and the paper
-- zeppelins are shot or struck on foot, and a fence credits every player beside it. A target struck also scores the two shows.
-- Estimates: the places and number of the zeppelins, the respawn times, one target for a show's score.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry`=127718;
UPDATE `creature_template` SET `KillCredit1`=127716, `KillCredit2`=128034 WHERE `entry`=127650;
UPDATE `creature_template` SET `faction`=190 WHERE `entry`=127708;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=124609;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=186 WHERE `Entry` IN (127650, 127708);

DELETE FROM `creature` WHERE `guid` BETWEEN 99998010 AND 99998015;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998010, 127708, 1643, 979, 1207, 38.85, 0, 20, 0, 0),
(99998011, 127708, 1643, 990, 1190, 38.85, 1.5, 20, 0, 0),
(99998012, 127708, 1643, 1000, 1212, 38.95, 3.1, 20, 0, 0),
(99998013, 127708, 1643, 970, 1222, 38.95, 4.6, 20, 0, 0),
(99998014, 127708, 1643, 962, 1198, 38.75, 0.8, 20, 0, 0),
(99998015, 127708, 1643, 1004, 1190, 38.85, 2.4, 20, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (127718, 124609);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(127718, 0, 0, 1, 64, 0, 0, 0, 0, 72, 0, 7, 0, 'Cooper - On gossip hello - Close Gossip'),
(127718, 0, 1, 0, 61, 0, 0, 0, 0, 33, 127718, 7, 0, 'Cooper - On gossip hello - Quest Credit'),
(124609, 0, 0, 0, 60, 2000, 2000, 2000, 2000, 33, 124609, 18, 14, 'Fence - Every 2 seconds - Players in 14 yd Quest Credit');
