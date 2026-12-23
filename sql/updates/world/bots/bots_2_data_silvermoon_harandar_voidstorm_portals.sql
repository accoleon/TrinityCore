-- The portals between Silvermoon City, The Den in Harandar and Howling Ridge in Voidstorm, and the way back of the
-- Mysterious Rootway at Fairbreeze Village. Positions, landings and player conditions: WaypointNode.db2, WaypointSafeLocs.db2
-- and WaypointEdge.db2 (edges 366, 367, 368, 372, 373, 374, 378, 384). Objects: the gameobject templates' own teleport spells.
-- A teleport spell without an object that names it is matched to its portal by the landing direction in SpellEffect.db2.
-- Estimates: the orientation of every portal (turned to its landing point); for the Portal to Harandar in Voidstorm the
-- creature (259832) and the spell (1228145); that a completed Midnight campaign alone opens the portals between Silvermoon City
-- and Howling Ridge (the condition of the Portal to Voidstorm, 135385, accepts it, WaypointEdge.db2 asks for Domus Penumbra).
-- Silvermoon City to The Ingress
-- to Howling Ridge
-- Howling Ridge to Silvermoon City
-- Silvermoon City to The Den
-- The Den to Silvermoon City
-- Howling Ridge to The Den
-- Harandar to Fairbreeze Village

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((17, 0, 1224058), (17, 0, 1225695), (18, 241792, 1227931), (18, 241900, 1234985), (18, 244380, 1260226), (18, 259832, 1228145));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(17, 0, 1224058, 0, 0, 56, 0, 152701, 0, 0, '', 'Portal: Silvermoon - Domus Penumbra completed'),
(17, 0, 1224058, 0, 1, 56, 0, 152501, 0, 0, '', 'Portal: Silvermoon - or the Midnight campaign is completed'),
(17, 0, 1225695, 0, 0, 56, 0, 152701, 0, 0, '', 'Portal: Voidstorm - Domus Penumbra completed'),
(17, 0, 1225695, 0, 1, 56, 0, 152501, 0, 0, '', 'Portal: Voidstorm - or the Midnight campaign is completed'),
(18, 241792, 1227931, 0, 0, 56, 0, 148339, 0, 0, '', 'Rootway to Harandar - the Harandar portals are unlocked'),
(18, 241900, 1234985, 0, 0, 56, 0, 137505, 0, 0, '', 'Eversong Rootway - The Root Cause taken or completed'),
(18, 244380, 1260226, 0, 0, 56, 0, 148339, 0, 0, '', 'Eversong Rootway in The Den - the Harandar portals are unlocked'),
(18, 259832, 1228145, 0, 0, 56, 0, 152501, 0, 0, '', 'Portal to Harandar at Howling Ridge - the Midnight campaign is completed');

DELETE FROM `creature` WHERE `guid` IN (99842200, 99842201, 99842202, 99842203);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `unit_flags`, `unit_flags2`) VALUES
(99842200, 241792, 0, 8500.54, -4372.4, -6.72635, 2.5138, 16777216, 768, 67110912),
(99842201, 244380, 2694, -274.071, -462.616, 934.153, 1.1805, 16777216, 768, 67110912),
(99842202, 259832, 2771, 882.469, -456.638, -123.435, 0.4944, 16777216, 768, 67110912),
(99842203, 241900, 2694, -241.535, -2167.84, 1175.05, 0.2351, 16777216, 768, 67110912);

DELETE FROM `gameobject` WHERE `guid` IN (99842200, 99842201, 99842202);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99842200, 504395, 0, 8536.5, -4325.63, 21.7092, 0.004, 0.002, 0.999998, 120, 255, 1),
(99842201, 628327, 2694, -285.512, -434.51, 934.046, 5.7792, 0.249334, -0.968418, 120, 255, 1),
(99842202, 523676, 2771, 889.745, -441.314, -123.81, 5.3852, 0.434058, -0.900885, 120, 255, 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (241792, 241900, 244380, 259832);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(241792, 1227931, 1),
(241900, 1234985, 1),
(244380, 1260226, 1),
(259832, 1228145, 1);

DELETE FROM `spell_script_names` WHERE `spell_id`=1214506;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1214506, 'spell_silvermoon_portal_effect_voidstorm');

DELETE FROM `spell_target_position` WHERE `ID` IN (1214507, 1224058, 1225695, 1227931, 1228145, 1234985, 1260226);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1214507, 0, 0, 2771, 1551.44, 1325.19, 34.1754),
(1224058, 0, 0, 0, 8554.22, -4325.56, 21.69),
(1225695, 0, 0, 2771, 895.82, -448.89, -124.024),
(1227931, 0, 0, 2694, -266.76, -444.85, 934.087),
(1228145, 0, 0, 2694, -266.76, -444.85, 934.087),
(1234985, 0, 0, 0, 7221.25, -4115.19, 102.95),
(1260226, 0, 0, 0, 8485.77, -4361.68, -7.4);
