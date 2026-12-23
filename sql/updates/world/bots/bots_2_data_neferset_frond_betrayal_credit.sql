-- quest 27922 "Traitors!" (Uldum, giver Prince Nadun 46872). Objective 266759 is creature credit
-- 47466 "Betrayal Credit" ("Neferset Secret uncovered"), delivered by using gameobject 206579 "Neferset Frond".

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=47473;

DELETE FROM `gameobject` WHERE `guid`=99310490;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99310490, 206579, 1, -10965.4, -1380.5, 35.53, 5.4266, 0.41537, -0.909653, 120, 255, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=47473 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(47473, 0, 0, 1, 54, 33, 47466, 7, 'Lost City Intro Betrayal Camera - On Just Summoned - Quest Credit \'Betrayal Credit\' (47466) to the summoner'),
(47473, 0, 1, 0, 61, 41, 3000, 1, 'Lost City Intro Betrayal Camera - Linked - Despawn in 3 seconds');
