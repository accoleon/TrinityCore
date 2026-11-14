-- Item 1003: the Bel'ameth (Amirdrassil, map 2444) portal network. Every portal is a type-22 gameobject whose
-- click spell force-casts (Effect 140) a teleport spell; the hub -> world teleports (Effect 15, TARGET_DEST_DB)
-- have no spell_target_position row, the world -> Bel'ameth dummies (Effect 3) are handled by
-- spell_belameth_portal_network (zone_moonglade.cpp), which casts effect 0's teleport spell. The dummies get a
-- row at their effect 0 landing too: the travel compiler follows the force-cast to the first spell with a row.
-- Gameobject positions: Zygor LibRover data_transit.lua 609-629 converted with uimap_world; z = vmap ground
-- (.bots position probe at the x,y). Landings: z = vmap ground + 0.2 (as item 898's 183.2 on ground 183.01).

SET @GGUID := 99307650; -- above 99307640 (highest guid in the 99307xxx block), 3 guids
SET @BZ := 183.2; -- Bel'ameth landing (item 898)

DELETE FROM `spell_target_position` WHERE `ID` IN (433012, 433017, 433021, 433022, 433020, 433024, 433171,
  444643, 433037, 444644, 444654, 433055, 444655, 444662, 433174, 444663, 444656, 433910, 444658);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
-- hub -> world (Orientation = DB2 EffectPosFacing)
(433012, 0, 0,    -9041.00,  917.70,  66.7, 5.338089, 0), -- Stormwind mage tower portal room (the landing of 121857, 123071, 332487, 370477)
(433017, 0, 1,     5534.17, -3624.85, 1567.2, 5.390450, 0), -- Mount Hyjal (vmap 1567.01)
(433021, 0, 1,     7413.85, -449.64,    0.9, 3.389604, 0), -- Darkshore (vmap 0.74)
(433022, 0, 1,     7413.85, -449.64,    0.9, 3.122569, 0),
(433020, 0, 1,     7413.85, -449.64,    0.9, 3.389604, 0), -- dummy: effect 0 landing
(433024, 0, 1220,  2284.82, 6584.34, 140.7, 1.417731, 0), -- Val'sharah (vmap 140.48)
(433171, 0, 1,    -4300.16, 2304.44,   10.0, 4.673294, 0), -- Feralas (vmap 9.79)
-- world -> Bel'ameth (eff0 / eff1 facing 1.032711 / 1.111251)
(444643, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(433037, 0, 2444, -1940.67, 6875.31, @BZ, 1.111251, 0),
(444644, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(444654, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(433055, 0, 2444, -1940.67, 6875.31, @BZ, 1.111251, 0),
(444655, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(444662, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(433174, 0, 2444, -1940.67, 6875.31, @BZ, 1.111251, 0),
(444663, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(444656, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0),
(433910, 0, 2444, -1940.67, 6875.31, @BZ, 1.111251, 0),
(444658, 0, 2444, -1940.67, 6875.31, @BZ, 1.032711, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (444644, 444655, 444663, 444658, 433020);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(444644, 'spell_belameth_portal_network'),
(444655, 'spell_belameth_portal_network'),
(444663, 'spell_belameth_portal_network'),
(444658, 'spell_belameth_portal_network'),
(433020, 'spell_belameth_portal_network');

DELETE FROM `gameobject` WHERE `guid` BETWEEN @GGUID AND @GGUID + 2;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@GGUID,     420914, 1,    0, 0, '0', 0, 0, 0, -1,  7416.44,  -454.81,    0.4, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0), -- Darkshore
(@GGUID + 1, 420920, 1220, 0, 0, '0', 0, 0, 0, -1,  2325.59,  6583.79, 147.3, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0), -- Val'sharah
(@GGUID + 2, 420983, 1,    0, 0, '0', 0, 0, 0, -1, -4346.96,  2320.42,  10.6, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0); -- Feralas
