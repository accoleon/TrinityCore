-- Researching the Storm (93970): the Research Console of Howling Ridge. Its option credits the communion and teaches
-- Amassing Voidlust (1225312), which the quest asks for; the core has no script action that teaches a spell, so a server-side
-- spell does. The spell comes before the credit: a learned spell does not complete a quest by itself, the next credit does.
-- Point: quest_poi_points and Zygor. Ground z: the navmesh floor.
-- A player whose communion is already counted without the spell learns it by coming near the console. Estimate: the console teaches the spell at once, without its own talent window.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10257042 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceEntry`=257042 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 4, 257042, 0, 0, 47, 0, 93970, 8, 0, 0, '', 'Research Console - teaches by approach when the communion is counted and the quest still open'),
(22, 4, 257042, 0, 0, 48, 0, 468011, 0, 1, 0, '', 'Research Console - teaches by approach when the communion is counted and the quest still open'),
(15, 10257042, 0, 0, 0, 47, 0, 93970, 8, 0, 0, '', 'Research Console - option while Researching the Storm is in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988177 AND 99988177;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988177, 257042, 2771, 715.4, -549.8, -168.39, 0, 120, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=257042;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=257042;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=257042;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES (257042, 10257042);
DELETE FROM `gossip_menu` WHERE `MenuID`=10257042;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (10257042, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10257042;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(10257042, 137576, 0, 0, '<Commune with the Console.>', 1);

DELETE FROM `serverside_spell` WHERE `Id`=8393970;
INSERT INTO `serverside_spell` (`Id`, `DifficultyID`, `SpellName`) VALUES (8393970, 0, 'Commune with the Console');
DELETE FROM `serverside_spell_effect` WHERE `SpellID`=8393970;
INSERT INTO `serverside_spell_effect` (`SpellID`, `EffectIndex`, `DifficultyID`, `Effect`, `EffectTriggerSpell`, `ImplicitTarget1`) VALUES (8393970, 0, 0, 36, 1225312, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (257042);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(257042, 0, 0, 1, 62, 10257042, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Research Console - On option - Close gossip'),
(257042, 0, 1, 2, 61, 0, 0, 0, 0, 0, 134, 8393970, 2, 7, 0, 0, 0, 0, 'Research Console - Linked - Invoker learns Amassing Voidlust'),
(257042, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 257081, 0, 7, 0, 0, 0, 0, 'Research Console - Linked - Credit the communion'),
(257042, 0, 3, 0, 10, 2, 15, 0, 0, 1, 134, 8393970, 2, 7, 0, 0, 0, 0, 'Research Console - Player within 15 yd - Invoker learns Amassing Voidlust');
