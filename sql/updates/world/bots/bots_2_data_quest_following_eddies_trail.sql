-- Following Eddie's Trail (48196): Eddie Norwington's horse stands on the path into Mistfall Cleft, and a click on him credits the find.
-- Place: the guide's point, height from the map.
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=127149;

DELETE FROM `creature` WHERE `guid`=99998450;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998450, 127149, 1643, 0, 1423.4, 826.6, 64.12, 2.1, 60, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=127149;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `target_type`, `comment`) VALUES
(127149, 0, 0, 1, 64, 72, 7, 'Hotshot - Clicked - Close gossip'),
(127149, 0, 1, 0, 61, 153, 7, 'Hotshot - Clicked - Talk credit');

-- The Trogg Cage stands round Eddie Norwington at the cleft's end: opened, it casts its upstream spell, the credit for freeing him.
DELETE FROM `gameobject` WHERE `guid`=99945326;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945326, 276262, 1643, 1589.6, 863.7, 84.9, 0, 0, 1, 20, 255, 1);
