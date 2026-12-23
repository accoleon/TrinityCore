-- Mount Hyjal's exit portals. Spells 84505/84506 (gameobjects 209080/209081, Deepholm return
-- portals) are in no DB2 or serverside_spell; 420918 "Portal to Bel'ameth" has no spawn and 444649's
-- dummy effect has no script (spell script spell_belameth_portal_network, zone_moonglade.cpp).
-- Teleport shape = DB2 spell 94565 (Effect 252, ImplicitTarget 25/17).

DELETE FROM `gameobject` WHERE `guid`=99307620;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99307620, 420918, 1, 616, 5038, 169, 5552.57, -3580.27, 1568, 1, 120, 255, 1);

DELETE FROM `serverside_spell` WHERE `Id` IN (84505, 84506);
INSERT INTO `serverside_spell` (`Id`, `DifficultyID`, `SpellName`) VALUES
(84505, 0, 'Portal to Stormwind'),
(84506, 0, 'Portal to Orgrimmar');

DELETE FROM `serverside_spell_effect` WHERE `SpellID` IN (84505, 84506);
INSERT INTO `serverside_spell_effect` (`SpellID`, `EffectIndex`, `DifficultyID`, `Effect`, `ImplicitTarget1`, `ImplicitTarget2`) VALUES
(84505, 0, 0, 252, 25, 17),
(84506, 0, 0, 252, 25, 17);

DELETE FROM `spell_script_names` WHERE `spell_id`=444649;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(444649, 'spell_belameth_portal_network');

DELETE FROM `spell_target_position` WHERE `ID` IN (84505, 84506, 433050, 444646, 444649);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(84505, 0, 0, 0, -8208.25, 429.244, 118.122, 0),
(84506, 0, 0, 1, 1445.21, -4499.56, 18.31, 0),
(433050, 0, 0, 2444, -1940.67, 6875.31, 183.2, 0),
(444646, 0, 0, 2444, -1940.67, 6875.31, 183.2, 0),
(444649, 0, 0, 2444, -1940.67, 6875.31, 183.2, 0),
(444649, 1, 0, 2444, -1940.67, 6875.31, 183.2, 0);
