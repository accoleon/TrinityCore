-- Mardum, The Fel Hammer: Cyana Nightglaive (97297) ends On Felbat Wings (39663) and starts The Keystone (38728).
-- Targeted port of stefalwow (third-party-cores/stefalwow 4fef639eb3): Mardum_Spawns.sql, Mardum_CreatureText.sql,
-- Mardum_Main.sql (The Keystone fixes, The Fel Hammer phasing). Phase 101 / 102 exist in Phase.db2.

-- The Keystone: started by Cyana, after On Felbat Wings, before Return to the Black Temple
DELETE FROM `creature_queststarter` WHERE `id` = 97297 AND `quest` = 38728;
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(97297, 38728, 69587);

DELETE FROM `quest_template_addon` WHERE `ID` = 38728;
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`) VALUES
(38728, 39663, 38729);

-- Cyana: two lines on accepting The Keystone, then the Fel Hammer Illidari engage Brood Queen Tyranna
UPDATE `creature_template` SET `ScriptName` = 'npc_cyana_nightglaive_fel_hammer', `AIName` = '' WHERE `entry` = 97297;

DELETE FROM `creature_text` WHERE `CreatureID` = 97297;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(97297, 0, 0, 'I''ll secure the exit portal back to the Black Temple once the others fly up here.', 12, 0, 100, 1, 0, 55096, 100418, 0, 'Cyana Nightglaive to Player'),
(97297, 1, 0, 'Hurry. Kayn has already launched the attack on Tyranna.', 12, 0, 100, 5, 0, 55095, 99829, 0, 'Cyana Nightglaive to Player');

-- The Fel Hammer phasing (area 7749)
-- Phase 101: once On Felbat Wings (39663) is complete, until The Keystone (38728) is complete
-- Phase 102: once The Keystone (38728) is complete, until Return to the Black Temple (38729) is rewarded
DELETE FROM `phase_area` WHERE `AreaId` = 7749 AND `PhaseId` IN (101, 102);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(7749, 101, 'Mardum - The Fel Hammer: after On Felbat Wings until The Keystone'),
(7749, 102, 'Mardum - The Fel Hammer: after The Keystone until Return to the Black Temple');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` IN (101, 102) AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 101, 0, 0, 0, 47, 0, 39663, 66, 0, 0, 0, 0, '', 'Phase 101 Fel Hammer active when quest 39663 On Felbat Wings is complete/rewarded'),
(26, 101, 0, 0, 0, 47, 0, 38728, 66, 0, 1, 0, 0, '', 'Phase 101 Fel Hammer NOT active when quest 38728 The Keystone is complete/rewarded'),
(26, 102, 0, 0, 0, 47, 0, 38728, 66, 0, 0, 0, 0, '', 'Phase 102 Fel Hammer active when quest 38728 The Keystone is complete/rewarded'),
(26, 102, 0, 0, 0, 47, 0, 38729, 64, 0, 1, 0, 0, '', 'Phase 102 Fel Hammer NOT active when quest 38729 Return to the Black Temple is rewarded');

-- Spawns (stefalwow Mardum_Spawns.sql, @CGUID offsets kept in the low digits): Cyana, Kor'vas, Allari, Kayn, Jace and
-- Brood Queen Tyranna on the Fel Hammer deck (phase 101); Kayn Sunfury 97303, The Keystone's ender, below deck (phase 102)
DELETE FROM `creature` WHERE `guid` IN (70707264, 70707269, 70707270, 70707312, 70707324, 70707325, 70707326);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `VerifiedBuild`) VALUES
(70707264, 97297, 1481, 7705, 7749, '0', 0, 101, 0, 1, 1467.73, 1411.56, 243.961, 0, 180, 0, 0, 69587),
(70707269, 97962, 1481, 7705, 7749, '0', 0, 101, 0, 1, 1551.17, 1400.62, 238.051, 0.825602, 180, 0, 0, 69587),
(70707270, 98712, 1481, 7705, 7749, '0', 0, 101, 0, 1, 1549.12, 1427.24, 238.051, 5.47223, 180, 0, 0, 69587),
(70707312, 97303, 1481, 7705, 7749, '0', 0, 102, 0, 1, 1626.92, 1413.98, 208.819, 0.0729072, 180, 0, 0, 69587),
(70707324, 93802, 1481, 7705, 7749, '0', 0, 101, 0, 0, 1569.95, 1413.47, 237.109, 3.14687, 180, 0, 0, 69587),
(70707325, 97244, 1481, 7705, 7749, '0', 0, 101, 0, 1, 1546.53, 1408.23, 238.051, 0.290365, 180, 0, 0, 69587),
(70707326, 97959, 1481, 7705, 7749, '0', 0, 101, 0, 1, 1545.84, 1418.86, 238.051, 5.94889, 180, 0, 0, 69587);
