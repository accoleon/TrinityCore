-- Worldbreaker Cell (375887) holding Ayasanth (196319) at Smoldering Perch, The Waking Shores, for quest
-- 65782 'Under Lock and Key'. Its lock (3402) names Unlocking (367879), whose reagent is the
-- Worldbreaker Cell Key (190612) the Worldbreaker Guards drop. The unlocked cell credits objective
-- 423353 (Ayasanth's cell unlocked, credit 185628) to its opener.

DELETE FROM `gameobject` WHERE `guid`=99470027;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470027, 375887, 2444, 2892.47, 1668.57, 122.134, 2.97378, 0.996482, 0.0838082, 120, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=375887;

DELETE FROM `smart_scripts` WHERE `entryorguid`=375887 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(375887, 1, 0, 0, 64, 1, 33, 185628, 7, 'Worldbreaker Cell - On used - Quest credit \'Ayasanth\'s cell unlocked\' (185628)');
