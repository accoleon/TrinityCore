-- The Azure Span, The Gleamfish 66724 (Ruriq 186157): catch three Gleamfish 187037 (item 194324 x3, objective
-- 427810; kill credit 428685) and place them in the Offering Basket (objective 427811, kill credit 186879
-- "Kill Credit: Gleamfish placed").
-- * Offering Basket 376279 (goober, cast bar "Placing", use spell 369950 Placing: removes Catching 369947 and plays
--   scene package 2884) had no spawn; it stands at Ruriq's camp (LoreWalker spawn, map 2444).
-- * Nothing credited 186879: [DNT] Ancestor RP Kill Credit 370029 is the one spell whose effect gives kill credit
--   186879 (client SpellEffect 90, target caster). Using the basket while 66724 is in the log with three Gleamfish
--   in the bags and the placing objective still open makes the player cast it.

DELETE FROM `gameobject` WHERE `guid` = 99475100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99475100, 376279, 2444, 13646, 0, '0', 0, 0, 0, -1, -4860.69, 541.891, 615.835, 2.04099, 0, 0, 0.852367, 0.522943, 300, 255, 1, '', NULL, 0);

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 376279;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 376279 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(376279, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 370029, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Offering Basket - On use - Invoker cast [DNT] Ancestor RP Kill Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 376279 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 376279, 1, 0, 48, 0, 427811, 0, 0, 0, 'Offering Basket - credit only while Gleamfish placed in basket is 0'),
(22, 1, 376279, 1, 0, 2, 0, 194324, 3, 0, 0, 'Offering Basket - credit only with three Gleamfish in the bags');
