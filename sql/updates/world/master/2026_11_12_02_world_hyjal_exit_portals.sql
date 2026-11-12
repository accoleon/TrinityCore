-- Item 898: Mount Hyjal's exit portals. Spells 84505/84506 (gameobjects 209080/209081, Deepholm return
-- portals) are in no DB2 or serverside_spell; 420918 "Portal to Bel'ameth" has no spawn and 444649's
-- dummy effect has no script (spell script spell_hyjal_portal_to_belameth, zone_moonglade.cpp).
-- Teleport shape = DB2 spell 94565 (Effect 252, ImplicitTarget 25/17).

SET @GGUID := 99307620; -- above the block max (99307612) and item 858's 99307613..14
SET @BZ := 183.2; -- Bel'ameth landing ground z: .bots position vmap ground 183.01 at (-1940.67, 6875.31), the hub portals sit at z 183-187

DELETE FROM `serverside_spell` WHERE `Id` IN (84505, 84506);
INSERT INTO `serverside_spell` (`Id`, `DifficultyID`, `CastingTimeIndex`, `RangeIndex`, `SpellName`) VALUES
(84505, 0, 1, 1, 'Portal to Stormwind'),
(84506, 0, 1, 1, 'Portal to Orgrimmar');

DELETE FROM `serverside_spell_effect` WHERE `SpellID` IN (84505, 84506);
INSERT INTO `serverside_spell_effect` (`SpellID`, `EffectIndex`, `DifficultyID`, `Effect`, `ImplicitTarget1`, `ImplicitTarget2`) VALUES
(84505, 0, 0, 252, 25, 17),
(84506, 0, 0, 252, 25, 17);

DELETE FROM `spell_target_position` WHERE `ID` IN (84505, 84506, 444649, 444646, 433050);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(84505, 0, 0, -8208.25, 429.244, 118.122, 0, 0),
(84506, 0, 1, 1445.21, -4499.56, 18.31, 0, 0),
(444649, 0, 2444, -1940.67, 6875.31, @BZ, 0, 0),
(444649, 1, 2444, -1940.67, 6875.31, @BZ, 0, 0),
(444646, 0, 2444, -1940.67, 6875.31, @BZ, 0, 0),
(433050, 0, 2444, -1940.67, 6875.31, @BZ, 0, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` = 444649;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (444649, 'spell_hyjal_portal_to_belameth');

DELETE FROM `gameobject` WHERE `guid` = @GGUID AND `id` = 420918;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@GGUID, 420918, 1, 616, 5038, '0', 0, 169, 0, -1, 5552.57, -3580.27, 1568, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0);
