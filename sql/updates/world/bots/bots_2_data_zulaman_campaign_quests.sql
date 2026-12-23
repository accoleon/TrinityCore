-- Zul'Aman campaign quests: the event credits and places no generator derives.
-- Isolation is turned in at the meeting in the Zari Lodge: Zul'jarra stands in the lodge, not on the way outside it.
-- The temple of Jan'alai has a level under its floor: Zul'jarra and the Coalesced Fire stand on the floor.
-- Embers to a Flame: the Coal of Jan'alai is taken from its pedestal and put back there when it is empowered. The
-- objectives are sequenced, so a click credits only the one that is open.
-- The kill that fills the progress bar empowers the coal: the bar's parts complete with it.
-- Goodwill Tour, "Go to the Altar of Malacrass": the area trigger at the altar, where the quest is turned in.

DELETE FROM `areatrigger` WHERE `SpawnId`=99462001;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(99462001, 99462001, 1, 0, 5040.2, -6565.2, 218.67, 0, 1, 'Goodwill Tour (86868) - Go to the Altar of Malacrass (turn-in point)');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99462001;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99462001, 1, 37619, 0, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id`=37619;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(37619, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=252208;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 252208, 0, 0, 47, 0, 86663, 8, 0, '', 'Coal of Jan\'alai - credits only on Embers to a Flame');

DELETE FROM `creature` WHERE `guid` IN (99482239, 99889000, 99889001);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482239, 236162, 1, 7214.07, -8564.17, 144.38, 4.016, 300),
(99889000, 236659, 1, 4392.56, -7737.73, 195.64, 2.34826, 300),
(99889001, 252208, 0, 7211.7, -8572.2, 144.52, 0, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=252208;

DELETE FROM `gameobject` WHERE `guid`=99475566;
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475566, 526964, 7214.07, -8574.01, 144.52, 1, 10, 255, 1);

DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (461887, 461888);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `SpellID`) VALUES
(461887, 1239453),
(461888, 1239453);

DELETE FROM `smart_scripts` WHERE `entryorguid`=252208 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(252208, 0, 0, 1, 64, 72, 0, 7, 'Coal of Jan\'alai - On gossip hello - Close gossip'),
(252208, 0, 1, 2, 61, 33, 245872, 7, 'Coal of Jan\'alai - On link - Credit for the empowered coal placed'),
(252208, 0, 2, 0, 61, 33, 252204, 7, 'Coal of Jan\'alai - On link - Credit for the coal taken');
