-- To the Ring (90620): the way into the Grudge Pit, Motta beside it, and the fight, whose teams, teammates and announcer
-- at_harandar_grudge_pit sends for each player in the pit.
-- Sources: Motta's point, the fighters' two points and their abilities (Wowhead), each team's names (the client's creature
-- labels 5582, 5586, 5587, two kills each), the way in and the pit's outline (the quest's map points), the texts (the client's).
-- Estimates: the order of the teams (the quest's objective order), who sends the credits, Boletus's place, every timer.

DELETE FROM `creature` WHERE `guid`=99862003;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99862003, 243179, 2694, 15355, -744.0, -1873.3, 920.87, 0.2, 300);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=243179;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (247291, 251571, 251573, 251749, 251750, 251751, 251754, 251755, 251756, 251758);

-- The credit marker of the fight stands for the hostile fighters of its waves.
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=251517;

DELETE FROM `npc_text` WHERE `ID`=303514;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(303514, 1, 303514);

DELETE FROM `gossip_menu` WHERE `MenuID`=10243179;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10243179, 303514);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=243179;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(243179, 10243179);

DELETE FROM `creature_text` WHERE `CreatureID`=247291;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(247291, 0, 0, '$p, your team has run out on you.', 12, 100, 300084, 'Boletus');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (243179, 247291, 251571, 251573, 251749, 251750, 251751, 251754, 251755, 251756, 251758);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(243179, 0, 0, 0, 64, 0, 0, 0, 0, 153, 0, 0, 0, 7, 0, 'Motta - On gossip hello - Talk credit to the invoker'),
(247291, 0, 0, 1, 54, 0, 0, 0, 0, 33, 251517, 0, 0, 7, 0, 'Boletus - Just summoned - Credit the fight in the Grudge Pit'),
(247291, 0, 1, 2, 61, 0, 0, 0, 0, 1, 0, 0, 1, 7, 0, 'Boletus - On link - Say that the team has run out'),
(247291, 0, 2, 3, 61, 0, 0, 0, 0, 64, 1, 0, 0, 7, 0, 'Boletus - On link - Store the player'),
(247291, 0, 3, 0, 61, 0, 0, 0, 0, 67, 1, 6000, 6000, 1, 0, 'Boletus - On link - Create timed event 1'),
(247291, 0, 4, 0, 59, 1, 0, 0, 0, 33, 247246, 0, 0, 12, 1, 'Boletus - On timed event 1 - Credit the disqualification'),
(251571, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 440162, 4096, 0, 2, 0, 'Wibwib - In Combat - Cast ''Lethargic Poison'''),
(251571, 0, 1, 0, 0, 1000, 2000, 6000, 8000, 11, 1262025, 4160, 0, 2, 0, 'Wibwib - In Combat - Cast ''Blow Dart'''),
(251573, 0, 0, 0, 0, 8000, 11000, 16000, 21000, 11, 1246010, 4096, 0, 1, 0, 'Vubvub - In Combat - Cast ''Healing Spores'''),
(251749, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 1246038, 4096, 0, 2, 0, 'Tuffcap - In Combat - Cast ''Festering Rend'''),
(251750, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 1246038, 4096, 0, 2, 0, 'Skullcap - In Combat - Cast ''Festering Rend'''),
(251751, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 1246038, 4096, 0, 2, 0, 'Fizzcap - In Combat - Cast ''Festering Rend'''),
(251754, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 440162, 4096, 0, 2, 0, 'Jomjom - In Combat - Cast ''Lethargic Poison'''),
(251755, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 440162, 4096, 0, 2, 0, 'Zibzib - In Combat - Cast ''Lethargic Poison'''),
(251756, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 1243763, 4096, 0, 2, 0, 'Kipkip - In Combat - Cast ''Spore Seekers'''),
(251758, 0, 0, 0, 0, 4000, 7000, 13000, 18000, 11, 1243763, 4096, 0, 2, 0, 'Vonto - In Combat - Cast ''Spore Seekers''');

-- 39544 is the area trigger of the optional objective at the way in, the other one the pit.
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99862001, 99862002);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(99862001, 99862001, 1, 2694, -763.6, -1893.8, 921.77, 0, 1, 'To the Ring - Run through the entryway'),
(99862002, 99862002, 1, 2694, -804, -1841, 911, 0, 1, 'To the Ring - the Grudge Pit');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99862001, 99862002);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99862001, 1, 39544, 0, 10, 10, ''),
(99862002, 1, 99862002, 1, 47, 47, 'at_harandar_grudge_pit');

DELETE FROM `areatrigger_template` WHERE `Id` IN (39544, 99862002);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(39544, 0),
(99862002, 1);
