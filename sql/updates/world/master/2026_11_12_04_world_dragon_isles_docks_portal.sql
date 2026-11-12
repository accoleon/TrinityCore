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
--  * The Stormwind steps before the crossing: Toddy Whiskers 189602 (starter of 66589 'Expeditionary
--    Coordination', beside Wrathion in Stormwind Keep) and Thaelin Darkanvil 189767 (66589's artisan) have no
--    spawn. Points = wowhead's (Stormwind City 79.8,27.2 and 38.0,35.2), 2 yd from the guide's (79.72,27.33 ->
--    (-8312.41, 337.78); 38.1,35.09 -> (-8402.29, 1060.93)); z from Wrathion 9004555 (2.1 yd) and gameobject
--    250817 (3.7 yd). Phases = their own phase_area rows (19125 'See Toddy Whiskers at Stormwind Keep': 66589
--    not taken; 19123 'See Thaelin Darkanvil': 66589 taken and the artisan objective 429652 not rewarded).
--  * The talk objectives of 66589 (Pathfinder Jeb 189763 -> 189771, Cataloger Wulferd 189765 -> 189770,
--    Thaelin 189767 -> 189772), 66596 'Whispers on the Winds' (Archmage Khadgar 193450 -> 184776) and 72240
--    'The Obsidian Warders' (Dervishian 198401 -> 198373) are a gossip option each (gossip_menu_option rows and
--    their conditions exist) that nothing scripts: SmartAI GOSSIP_SELECT -> KILLEDMONSTER on the invoker, then
--    close the gossip. Khadgar's credit has its own spell, 382634 'Play Movie' (effect 0 movie 962, effect 1
--    kill credit 184776): the player casts it on itself, as Wrathion's 189569 gossip casts 373796.
-- Idempotent: DELETE then INSERT / UPDATE.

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

-- Cataloger Wulferd 189765 (66589's scholar): TC's only spawn, guid 9000008, is the build-46702 Trade District
-- point (Stormwind City 63.2,70.0). The guide's step (32.89,34.61 -> (-8396.73, 1151.45)) and wowhead's two other
-- points (33.0,34.4 / 33.0,34.6) are the harbor, beside Pathfinder Jeb and Thaelin. Its phase 19121 is the only
-- phase that shows Wulferd for 66589 (66589 in progress or complete, objective 429654 not rewarded), so a second
-- spawn in it would show two Wulferds at once: the row moves to the harbor instead, at the midpoint of wowhead's
-- harbor points; z 18.03 = the harbor floor of the spawns around it (Dockhand 313633 9.9 yd, Zelena Moonbreak
-- 651101 10.9 yd, Kiruud the Relentless 651102 14.8 yd, all 18.03). Area 4411 Stormwind Harbor (Jeb's).
UPDATE `creature` SET `areaId` = 4411, `position_x` = -8395.46, `position_y` = 1149.54, `position_z` = 18.03
WHERE `guid` = 9000008 AND `id` = 189765;

-- Toddy Whiskers 189602 (Stormwind Keep) and Thaelin Darkanvil 189767 (66589)
DELETE FROM `creature` WHERE `guid` IN (@CGUID+1, @CGUID+2);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID+1, 189602, 0, 1519, 6292, '0', 0, 19125, 0, -1, 0, 0, -8310.90, 336.39, 155.43, 3.8189, 300, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+2, 189767, 0, 1519, 4411, '0', 0, 19123, 0, -1, 0, 0, -8403.57, 1062.67, 31.63, 2.4260, 300, 0, 0, NULL, 0, NULL, '', NULL, 0);

-- The intro's recruit/report gossips credit their objective
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (189763, 189765, 189767, 193450, 198401);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (189763, 189765, 189767, 193450, 198401) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(189763, 0, 0, 1, 62, 0, 100, 0, 28056, 0, 0, 0, 0, '', 33, 189771, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Pathfinder Jeb - On gossip option 0 selected - Quest credit Recruit Explorers (66589)'),
(189763, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Pathfinder Jeb - On gossip option 0 selected - Close gossip'),
(189765, 0, 0, 1, 62, 0, 100, 0, 28057, 0, 0, 0, 0, '', 33, 189770, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Cataloger Wulferd - On gossip option 0 selected - Quest credit Recruit Scholars (66589)'),
(189765, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Cataloger Wulferd - On gossip option 0 selected - Close gossip'),
(189767, 0, 0, 1, 62, 0, 100, 0, 28058, 0, 0, 0, 0, '', 33, 189772, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Thaelin Darkanvil - On gossip option 0 selected - Quest credit Recruit Artisans (66589)'),
(189767, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Thaelin Darkanvil - On gossip option 0 selected - Close gossip'),
(193450, 0, 0, 1, 62, 0, 100, 0, 28626, 0, 0, 0, 0, '', 85, 382634, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Archmage Khadgar - On gossip option 0 selected - Gossip player: Cast Play Movie 382634 on self (kill credit 184776, 66596)'),
(193450, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Archmage Khadgar - On gossip option 0 selected - Close gossip'),
(198401, 0, 0, 1, 62, 0, 100, 0, 30045, 0, 0, 0, 0, '', 33, 198373, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Dervishian - On gossip option 0 selected - Quest credit Recruit Dracthyr (72240)'),
(198401, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Dervishian - On gossip option 0 selected - Close gossip');

-- The Stormwind harbor phases follow 66589's and 72240's objectives: 19121/19122/19123 (each recruit: its own
-- objective 429654/429653/429652 not done), 19176 'See Expedition Crew at Stormwind Harbor' (Toddy Whiskers 189077,
-- the ender of both: 66589 complete or rewarded) and 19820 (Dervishian: 72240 in progress). Completing an objective
-- re-evaluates the phase shift only when its completion effect says so (Player::UpdateQuestObjectiveProgress ->
-- PhasingHandler::OnConditionChange); without these rows a player who completes 66589 at the harbor (area 4411, the
-- same area as Toddy 189077) never sees Toddy until an area change, and the turn-in has no ender in sight.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (429652, 429653, 429654, 431790);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `GameEventID`, `SpellID`, `ConversationID`, `UpdatePhaseShift`, `UpdateZoneAuras`) VALUES
(429652, NULL, NULL, NULL, 1, 0),
(429653, NULL, NULL, NULL, 1, 0),
(429654, NULL, NULL, NULL, 1, 0),
(431790, NULL, NULL, NULL, 1, 0);
