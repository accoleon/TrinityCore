-- Item 912: the Stormwind docks crossing to the Dragon Isles for quest 67700 'To the Dragon Isles!' (Alliance).
-- Objective 0 (credit 194131 'Take the portal or the ship') comes from spell 464137 'Portal to Dragon Isles'
-- (effect 0 TELEPORT_UNITS target 1/17 -> spell_target_position, effect 1 kill credit 194131), cast by gameobject
-- 466766 'Portal to the Dragon Isles' (type 22 SPELLCASTER, Data0 464137): template only, no spawn in any core,
-- no spell_target_position. The sequenced objective 2 'Arrive at Shore' (credit 188954) and the hidden RP
-- objectives (194133, 194132, 194134) are granted only by spell 383051 'Start: Boat Landing RP [DNT]' (its
-- effects 0..4 are kill credits 194131, 194133, 188954, 194132, 194134, in objective order), which nothing casts.
-- The quest's ender Toddy Whiskers 189022 (Wingrest Embassy, starter of 70122) has no spawn and 67700 has no
-- creature_questender row.
--
--  * gameobject 466766 at the Stormwind docks, RXP's point Stormwind City (uiMap 84) 23.22,55.00 ->
--    (-8632.92, 1319.47) through the guide compiler's uimap_world; z 5.3156 = the dock floor of the spawns
--    within 4 yd (139088 at (-8632.42, 1322.67, 5.31558)); unphased: usable by any Alliance player.
--  * Alliance only: a spell condition on 464137 (Spell::CheckCast, ConditionTarget 0 = the user, which casts
--    it: GameObject::Use's default spellCaster) and an object-visibility condition on gameobject 466766.
--  * spell_target_position 464137/0 = Toddy Whiskers 189022's new spawn at the Wingrest Embassy camp, the
--    guide's turn-in point The Waking Shores (uiMap 2022) 82.13,31.88 -> (3676.63, -1898.75), nudged 1.8 yd
--    clear of Thaelin Darkanvil 189021 (3676.61, -1897.77, 7.654); z 7.65 = the camp floor of 189021/189035.
--  * a server-side areatrigger (Flags 1 = IsServerSide, sphere radius 10) at the camp point: a player on
--    67700 with objective 0 done and 'Arrive at Shore' not done casts 383051 on itself
--    (areatrigger_template_actions CAST: a static spawn's caster is the entering unit, AreaTrigger::DoActions).
--  * creature_questender 189022 -> 67700.
-- Idempotent: DELETE then INSERT.

SET @OGUID := 99307630;  -- above 99307620 (item 898's Hyjal portal)
SET @CGUID := 99307630;  -- above 99307614 (item 858)
SET @AT    := 524020;    -- custom areatrigger ids: above 524001..524012 (dungeon entrances)
SET @TX := 3678.2; SET @TY := -1899.6; SET @TZ := 7.65; SET @TO := 3.4114; -- Toddy 189022 = the landing point (464137's EffectPosFacing)

-- The portal
DELETE FROM `gameobject` WHERE `guid` = @OGUID;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID, 466766, 0, 1519, 4411, '0', 0, 0, 0, -1, -8632.92, 1319.47, 5.3156, 5.0487, 0, 0, 0.578789, -0.815477, 120, 255, 1, '', NULL, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceEntry` = 464137;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` = 466766;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 464137, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Portal to Dragon Isles (Stormwind docks) - Alliance only'),
(32, 8, 466766, 0, 0, 6, 0, 469, 0, 0, '', 0, 0, 0, '', 'Portal to the Dragon Isles (Stormwind docks) - visible to Alliance only');

DELETE FROM `spell_target_position` WHERE `ID` = 464137;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(464137, 0, 2444, @TX, @TY, @TZ, @TO, 0);

-- Toddy Whiskers at the Wingrest Embassy, the quest's ender
DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID, 189022, 2444, 13644, 13722, '0', 0, 0, 0, -1, 0, 0, @TX, @TY, @TZ, @TO, 300, 0, 0, NULL, 0, NULL, '', NULL, 0);

DELETE FROM `creature_questender` WHERE `id` = 189022 AND `quest` = 67700;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(189022, 67700, 0);

-- 'Arrive at Shore': walk into the Wingrest camp
DELETE FROM `areatrigger` WHERE `SpawnId` = @AT AND `IsCustom` = 1;
DELETE FROM `areatrigger_create_properties` WHERE `Id` = @AT AND `IsCustom` = 1;
DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId` = @AT AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` = @AT AND `IsCustom` = 1;

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(@AT, 1, 1, 0, 0, 0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(@AT, 1, 0, 383051, 0);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(@AT, 1, @AT, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, '', 0);

INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(@AT, @AT, 1, 2444, '0', 3676.63, -1898.75, 7.65, 0, 0, 0, 0, '', 'Wingrest Embassy camp - quest 67700 Arrive at Shore (cast 383051)', 0);

-- Only a player on 67700 (in progress) with objective 0 done (429236) and 'Arrive at Shore' (429238) not done.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 28 AND `SourceGroup` = @AT AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(28, @AT, 1, 0, 0, 47, 0, 67700, 8, 0, '', 0, 0, 0, '', 'Wingrest camp areatrigger - quest 67700 in progress'),
(28, @AT, 1, 0, 0, 48, 0, 429236, 0, 1, '', 0, 0, 0, '', 'Wingrest camp areatrigger - 67700 objective 0 (portal or ship) done'),
(28, @AT, 1, 0, 0, 48, 0, 429238, 0, 0, '', 0, 0, 0, '', 'Wingrest camp areatrigger - 67700 Arrive at Shore not done');
