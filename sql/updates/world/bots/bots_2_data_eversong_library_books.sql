-- Eversong library: three books are chests whose loot is a quest item, and a fourth book is read where it lies.
-- Range of Knowledge (91452): the library gives the extra action button Return Books (1258408), whose spell credits the return; the button goes with
-- the library or with the credit. The circle's radius, 20 yd, takes in both
-- guides' points for the return (an estimate).

DELETE FROM `gameobject` WHERE `guid` IN (99898200, 99898201, 99898202, 99898203);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99898200, 555830, 7613.26, -5174.42, 109.54, 0.110155, -0.0550497, -0.998484, 300, 255, 1),
(99898201, 555878, 7592.08, -5190.16, 107.058, 2.61999, -0.966184, -0.257855, 300, 255, 1),
(99898202, 555829, 7518.8, -5245.16, 109.8, 0.110155, -0.0550497, -0.998484, 300, 255, 1),
(99898203, 555832, 7460.42, -5212.9, 105.2, 2.66483, -0.971721, -0.236132, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (555829, 555830, 555832);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(555829, 0, 254558, 1),
(555830, 0, 254557, 1),
(555832, 0, 254559, 1);

UPDATE `gameobject_template` SET `Data1`=555829 WHERE `entry`=555829;
UPDATE `gameobject_template` SET `Data1`=555830 WHERE `entry`=555830;
UPDATE `gameobject_template` SET `Data1`=555832 WHERE `entry`=555832;

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99945405);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99945405, 99945405, 1, 0, 7591, -5191, 107.06, 0, 'SmartAreaTriggerAI', 'Range of Knowledge 91452 - the Farstrider Library');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99945405) AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99945405, 1, 99945405, 1, 20, 20);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99945405) AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99945405, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((13, 1, 1258415, 0), (22, 1, 99945405, 12));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 1258415, 0, 0, 31, 0, 3, 258969, 0, '', 0, 'Return Books: aimed at Arcanist Taemin in the library'),
(22, 1, 99945405, 12, 0, 47, 0, 91452, 8, 0, '', 0, 'Farstrider Library: the button while the quest is in progress'),
(22, 1, 99945405, 12, 0, 48, 0, 463163, 0, 0, '', 0, 'Farstrider Library: the button until its objective is done');

INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(91452, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((99945405, 12), (91452, 5));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(99945405, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1258408, 2, 7, 0, 'Farstrider Library - Player Enters - Give The Button'),
(99945405, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1258408, 0, 7, 0, 'Farstrider Library - Player Leaves - Take The Button'),
(91452, 5, 0, 0, 48, 463163, 0, 0, 0, 28, 1258408, 0, 7, 0, 'Range of Knowledge - Books Returned - Take The Button');
