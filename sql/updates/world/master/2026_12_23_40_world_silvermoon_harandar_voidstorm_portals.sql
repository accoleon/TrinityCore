-- The portals between Silvermoon City, The Den in Harandar and Howling Ridge in Voidstorm, and the way back of the
-- Mysterious Rootway at Fairbreeze Village. Positions, landings and player conditions: WaypointNode.db2, WaypointSafeLocs.db2
-- and WaypointEdge.db2 (edges 366, 367, 368, 372, 373, 374, 378, 384). Objects: the gameobject templates' own teleport spells.
-- A teleport spell without an object that names it is matched to its portal by the landing direction in SpellEffect.db2.
-- Estimates: the orientation of every portal (turned to its landing point); for the Portal to Harandar in Voidstorm the
-- creature (259832) and the spell (1228145); that a completed Midnight campaign alone opens the portals between Silvermoon City
-- and Howling Ridge (the condition of the Portal to Voidstorm, 135385, accepts it, WaypointEdge.db2 asks for Domus Penumbra).

DELETE FROM `spell_target_position` WHERE `ID` IN (1214507,1225695,1224058,1227931,1260226,1228145,1234985) AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`OrderIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`VerifiedBuild`) VALUES
(1214507,0,0,2771,1551.44,1325.19,34.1754,NULL,0), -- Silvermoon City to The Ingress
(1225695,0,0,2771,895.82,-448.89,-124.024,NULL,0), -- to Howling Ridge
(1224058,0,0,0,8554.22,-4325.56,21.69,NULL,0),     -- Howling Ridge to Silvermoon City
(1227931,0,0,2694,-266.76,-444.85,934.087,NULL,0), -- Silvermoon City to The Den
(1260226,0,0,0,8485.77,-4361.68,-7.4,NULL,0),      -- The Den to Silvermoon City
(1228145,0,0,2694,-266.76,-444.85,934.087,NULL,0), -- Howling Ridge to The Den
(1234985,0,0,0,7221.25,-4115.19,102.95,NULL,0);    -- Harandar to Fairbreeze Village

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99842200 AND 99842202;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(99842200,504395,0,'0',8536.5,-4325.63,21.7092,0.004,0,0,0.002,0.999998,120,255,1,0),
(99842201,628327,2694,'0',-285.512,-434.51,934.046,5.7792,0,0,0.249334,-0.968418,120,255,1,0),
(99842202,523676,2771,'0',889.745,-441.314,-123.81,5.3852,0,0,0.434058,-0.900885,120,255,1,0);

DELETE FROM `creature` WHERE `guid` BETWEEN 99842200 AND 99842203;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`VerifiedBuild`) VALUES
(99842200,241792,0,'0',8500.54,-4372.4,-6.72635,2.5138,120,0,0,16777216,768,67110912,0),
(99842201,244380,2694,'0',-274.071,-462.616,934.153,1.1805,120,0,0,16777216,768,67110912,0),
(99842202,259832,2771,'0',882.469,-456.638,-123.435,0.4944,120,0,0,16777216,768,67110912,0),
(99842203,241900,2694,'0',-241.535,-2167.84,1175.05,0.2351,120,0,0,16777216,768,67110912,0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (241792,244380,259832,241900);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(241792,1227931,1,0),
(244380,1260226,1,0),
(259832,1228145,1,0),
(241900,1234985,1,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (241792,244380,259832,241900);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry` IN (1224058,1225695);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,241792,1227931,0,0,56,0,148339,0,0,0,0,0,'','Rootway to Harandar - the Harandar portals are unlocked'),
(18,244380,1260226,0,0,56,0,148339,0,0,0,0,0,'','Eversong Rootway in The Den - the Harandar portals are unlocked'),
(18,259832,1228145,0,0,56,0,152501,0,0,0,0,0,'','Portal to Harandar at Howling Ridge - the Midnight campaign is completed'),
(18,241900,1234985,0,0,56,0,137505,0,0,0,0,0,'','Eversong Rootway - The Root Cause taken or completed'),
(17,0,1224058,0,0,56,0,152701,0,0,0,0,0,'','Portal: Silvermoon - Domus Penumbra completed'),
(17,0,1224058,0,1,56,0,152501,0,0,0,0,0,'','Portal: Silvermoon - or the Midnight campaign is completed'),
(17,0,1225695,0,0,56,0,152701,0,0,0,0,0,'','Portal: Voidstorm - Domus Penumbra completed'),
(17,0,1225695,0,1,56,0,152501,0,0,0,0,0,'','Portal: Voidstorm - or the Midnight campaign is completed');

DELETE FROM `spell_script_names` WHERE `spell_id`=1214506;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1214506,'spell_silvermoon_portal_effect_voidstorm');
