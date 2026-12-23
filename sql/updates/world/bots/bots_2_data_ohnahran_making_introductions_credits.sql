-- Making Introductions (quest 65801), Ohn'ahran Plains. Objectives: Ohn Seshteng 184595 (423447), Aru and Belika
-- 186176 (423448), Beastmaster Nuqut 186183 (423460). Nuqut had no spawn, AIName or script; Aru, Belika and
-- Ohn Seshteng were not spawned at the camp by the quest giver and Aru/Belika carried no gossip flag.
-- LoreWalker's spawns (phase 0), Nuqut's SmartAI hello credit and stable master gossip menu 9821 are copied;
-- the credit fires only while 65801 is taken.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=186183;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 186183, 0, 0, 9, 0, 65801, 0, 0, '', 'Beastmaster Nuqut - credit 186183 only while Making Introductions is taken');

DELETE FROM `creature` WHERE `guid` IN (99467466, 99467467, 99467468);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99467466, 186183, 2444, 1, 115.877, 463.845, 351.358, 2.92408, 120),
(99467467, 184595, 2444, 1, 372.723, 340.173, 355.812, 2.83508, 300),
(99467468, 186176, 2444, 1, 79.8515, 327.749, 348.844, 3.19479, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (184595, 186175, 186176);
UPDATE `creature_template` SET `faction`=35, `npcflag`=4194435, `AIName`='SmartAI' WHERE `entry`=186183;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=186183;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(186183, 9821, 47936);

DELETE FROM `smart_scripts` WHERE `entryorguid`=186183 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(186183, 0, 0, 0, 64, 33, 186183, 7, 'Beastmaster Nuqut - On gossip hello - Give kill credit Beastmaster Nuqut (186183)');
