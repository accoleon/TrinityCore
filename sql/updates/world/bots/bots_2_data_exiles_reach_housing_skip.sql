-- The housing skip of Exile's Reach: player choice 986 on the beach after the shipwreck, level 10, the neighborhood
-- of the character's faction and its portal to the capital (scripts: zone_exiles_reach.cpp).
-- Shown on the server event "housing" of the shipwreck's client scene (SceneScriptText 23100, package 2708).
-- Choice id: spell 1256330 "Exit Exile's Reach (DNT)", effect 205, MiscValue 986. Response 5403: RestedXP's
-- `.choose 5403` on the beach. The texts and response 5404 are a reconstruction from the spell's description and
-- the guides' "Go to Housing".
DELETE FROM `playerchoice` WHERE `ChoiceId`=986;
INSERT INTO `playerchoice` (`ChoiceId`, `Question`, `ScriptName`) VALUES
(986, 'Choose where you want to go next.', 'playerchoice_exit_exiles_reach');

DELETE FROM `playerchoice_response` WHERE `ChoiceId`=986;
INSERT INTO `playerchoice_response` (`ChoiceId`, `ResponseId`, `Index`, `Header`, `Answer`, `Description`, `Confirmation`) VALUES
(986, 5403, 0, 'Housing', 'Go to Housing', 'Advance to level 10 and travel to your faction''s neighborhood. You will leave Exile''s Reach.', ''),
(986, 5404, 1, 'Exile''s Reach', 'Stay', 'Continue your adventure in Exile''s Reach.', '');

-- 1235764 is the spell of both neighborhood portals and is in no client data
DELETE FROM `serverside_spell` WHERE `Id`=1235764;
INSERT INTO `serverside_spell` (`Id`, `DifficultyID`, `SpellName`) VALUES
(1235764, 0, 'Portal to the capital from a neighborhood');

DELETE FROM `serverside_spell_effect` WHERE `SpellID`=1235764;
INSERT INTO `serverside_spell_effect` (`SpellID`, `EffectIndex`, `DifficultyID`, `Effect`, `ImplicitTarget1`) VALUES
(1235764, 0, 0, 3, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1258123, 1235764);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1258123, 'spell_housing_teleport_dnt'),
(1235764, 'spell_neighborhood_portal_to_capital');

-- Neighborhood arrivals; the capitals' portal rooms, where the other portals to the two cities land
DELETE FROM `spell_target_position` WHERE `ID` IN (1258476, 1258484, 1252453, 1252454);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1258476, 0, 0, 2735, 3774.97, -151.89, 191.22, 2.725157),
(1258484, 0, 0, 2736, 2053.6, 175.468, 175.12, 0),
(1252453, 0, 0, 0, -9041.61, 917.32, 66.69, 0),
(1252454, 0, 0, 1, 1445.21, -4499.56, 18.31, 0);

UPDATE `gameobject_template` SET `name`='Portal to Stormwind' WHERE `entry`=543405;
DELETE FROM `gameobject_template` WHERE `entry`=531766;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data3`, `Data6`) VALUES
(531766, 22, 66649, 'Portal to Orgrimmar', 2, 1235764, 1, 1);

DELETE FROM `gameobject` WHERE `guid` IN (99936001, 99936002);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936001, 543405, 2735, 16105, 16105, 3806.18, -159.785, 192.54, 2.91552, 0.9936182, 0.1127958, 120, 255, 1),
(99936002, 531766, 2736, 15524, 15524, 2092.12, 189.679, 176.748, 3.40744, 0.9911805, -0.1325188, 120, 255, 1);
