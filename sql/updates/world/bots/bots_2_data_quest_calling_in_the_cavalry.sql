-- Calling in the Cavalry (92396): the circle at each of the three runestones gives the extra action button Make Delivery! (1256891, 1257059 and
-- 1257061), whose spell credits that delivery; the button goes with the circle or with the credit.
-- Places: quest_poi_points. Estimate: the circles' radius of 12 yd.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99945402, 99945403, 99945404);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99945402, 99945402, 1, 0, 6605, -3555, 28.2, 0, 'SmartAreaTriggerAI', 'Calling in the Cavalry 92396 - Ath\'ran\'s Runestone'),
(99945403, 99945403, 1, 0, 6758, -4882, 167.8, 0, 'SmartAreaTriggerAI', 'Calling in the Cavalry 92396 - Runestone Shan\'dor'),
(99945404, 99945404, 1, 0, 6230, -5652, 204.8, 0, 'SmartAreaTriggerAI', 'Calling in the Cavalry 92396 - Dawnstar Spire\'s Runestone');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99945402, 99945403, 99945404) AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99945402, 1, 99945402, 1, 12, 12),
(99945403, 1, 99945403, 1, 12, 12),
(99945404, 1, 99945404, 1, 12, 12);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99945402, 99945403, 99945404) AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99945402, 1, 1),
(99945403, 1, 1),
(99945404, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((22, 1, 99945402, 12), (22, 1, 99945403, 12), (22, 1, 99945404, 12));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 99945402, 12, 0, 47, 0, 92396, 8, 0, '', 0, 'Ath\'ran\'s Runestone: the button while the quest is in progress'),
(22, 1, 99945402, 12, 0, 48, 0, 464551, 0, 0, '', 0, 'Ath\'ran\'s Runestone: the button until its objective is done'),
(22, 1, 99945403, 12, 0, 47, 0, 92396, 8, 0, '', 0, 'Runestone Shan\'dor: the button while the quest is in progress'),
(22, 1, 99945403, 12, 0, 48, 0, 464553, 0, 0, '', 0, 'Runestone Shan\'dor: the button until its objective is done'),
(22, 1, 99945404, 12, 0, 47, 0, 92396, 8, 0, '', 0, 'Dawnstar Spire\'s Runestone: the button while the quest is in progress'),
(22, 1, 99945404, 12, 0, 48, 0, 464555, 0, 0, '', 0, 'Dawnstar Spire\'s Runestone: the button until its objective is done');

INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(92396, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((92396, 5), (99945402, 12), (99945403, 12), (99945404, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(92396, 5, 0, 0, 48, 464551, 0, 0, 0, 28, 1256891, 0, 7, 0, 'Calling in the Cavalry - Ath\'ran\'s Runestone Supplied - Take The Button'),
(92396, 5, 1, 0, 48, 464553, 0, 0, 0, 28, 1257059, 0, 7, 0, 'Calling in the Cavalry - Runestone Shan\'dor Supplied - Take The Button'),
(92396, 5, 2, 0, 48, 464555, 0, 0, 0, 28, 1257061, 0, 7, 0, 'Calling in the Cavalry - Dawnstar Spire\'s Runestone Supplied - Take The Button'),
(99945402, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1256891, 2, 7, 0, 'Ath\'ran\'s Runestone - Player Enters - Give The Button'),
(99945402, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1256891, 0, 7, 0, 'Ath\'ran\'s Runestone - Player Leaves - Take The Button'),
(99945403, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1257059, 2, 7, 0, 'Runestone Shan\'dor - Player Enters - Give The Button'),
(99945403, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1257059, 0, 7, 0, 'Runestone Shan\'dor - Player Leaves - Take The Button'),
(99945404, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1257061, 2, 7, 0, 'Dawnstar Spire\'s Runestone - Player Enters - Give The Button'),
(99945404, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1257061, 0, 7, 0, 'Dawnstar Spire\'s Runestone - Player Leaves - Take The Button');
