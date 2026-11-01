-- Earthen 'New Awakenings' exit chain on map 2739 (Hall of Awakening) with functional data:
--   79202 "Rock Beats Rock" -> 79203 "Authorization: Negated" -> 79204 "Whoever You Want to Be"
--   -> 81886 "For the Alliance" (race 85) / 81888 "For the Horde" (race 84) -> the faction portal
--   -> 81887 / 81889 "Stranger in a Strange Land" at the capital.
-- Not retail-accurate: positions are the Zygor guide points (Earthen Starter (10-11), steps 10-25), z read on the
-- slice (navmesh/vmap at each point). Upstream spawns on 2739 (2026_10_26_01_world.sql, 2026_10_29_00_world.sql) cover
-- quest 79200 only; nothing below duplicates them.
-- creature guids 99275090..99275105, gameobject guids 70708115..70708116 (above the DB's max guids).

-- The duplicate Dawn 221839: upstream spawns guid 10006985 (phase 23759); the item-671 copy goes.
DELETE FROM `creature` WHERE `guid` = 99275074;

-- Templates used by no other spawn or script.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (227273, 221898, 221890);
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 221917;   -- Phalanx of Authorization: the 79203 kill target
-- The fighting NPCs scale to the player as the quests do (ContentTuning 863, the chain's: min level 10, scaling);
-- without it they spawn at the expansion's top level.
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 863 WHERE `Entry` IN (227273, 221917) AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` BETWEEN 99275090 AND 99275105;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
-- Step 11: Awakened Machinists around the spar point (1430.77, 144.052), so a bot finds an idle one while another resets.
(99275090, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1436.77, 144.052, 24.6, 3.1, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
(99275091, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1424.77, 144.052, 24.6, 0.0, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
(99275092, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1430.77, 150.052, 24.6, 4.7, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
(99275093, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1430.77, 138.052, 24.6, 1.6, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
(99275094, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1435.0, 148.3, 24.6, 3.9, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
(99275095, 227273, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1426.5, 139.8, 24.6, 0.8, 30, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 0),
-- Step 12-13: Dawn (ends 79202) and Speaker Kuldas (starts 79203).
(99275096, 221889, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1440.56, 257.686, 46.0, 4.7, 120, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 0),
(99275097, 221898, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1438.44, 256.358, 46.0, 4.7, 120, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 0),
-- Step 14: Phalanx of Authorization (79203 kill), two so a second bot does not wait out a respawn.
(99275098, 221917, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1432.6, 304.059, 46.0, 4.7, 30, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99275099, 221917, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1437.6, 306.059, 46.0, 4.7, 30, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
-- Step 15: Speaker Kuldas (ends 79203, starts 79204).
(99275100, 221900, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1441.27, 385.922, 57.0, 4.7, 120, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 0),
-- Step 16-17: Dawn in the Awakening Vestibule (credit 223288, ends 79204, starts 81886/81888).
(99275101, 221890, 2739, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1431.89, 453.802, 59.7, 4.7, 120, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 0),
-- Step 21: Adhelda (ends 81887) in the Stormwind Embassy; steps 23/25: Ambassador Blackguard (ends 81888, starts 81889) and
-- Brunhold (ends 81889) at the Orgrimmar embassy.
(99275102, 224806, 0, 1519, 9171, '0', 0, 0, 0, -1, 0, 0, -8200.63, 746.268, 76.7, 4.7, 120, 0, 0, NULL, 0, 2, NULL, NULL, NULL, '', NULL, 0),
(99275103, 133407, 1, 1637, 0, '0', 0, 0, 0, -1, 0, 0, 1564.1, -4191.49, 53.7, 4.7, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99275104, 224807, 1, 1637, 0, '0', 0, 0, 0, -1, 0, 0, 1554.25, -4215.67, 54.1, 4.7, 120, 0, 0, NULL, 0, 2, NULL, NULL, NULL, '', NULL, 0);

-- Steps 18 / 22: the faction portals at the Zygor points (Hall of Awakening/0 7.26,46.31 and 7.12,52.76).
DELETE FROM `gameobject` WHERE `guid` BETWEEN 70708115 AND 70708116;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(70708115, 442743, 2739, 0, 0, '0', 0, 0, 0, -1, 1451.77, 465.749, 59.6, 4.7, 0, 0, -0.7109, 0.7033, 120, 255, 1, '', NULL, 0),
(70708116, 442744, 2739, 0, 0, '0', 0, 0, 0, -1, 1413.72, 466.988, 59.6, 4.7, 0, 0, -0.7109, 0.7033, 120, 255, 1, '', NULL, 0);

-- The portal spells' destinations (effect 0, SPELL_EFFECT 252, ImplicitTarget2 17 = TARGET_DEST_DB): the Bot.StartFastForward hubs.
DELETE FROM `spell_target_position` WHERE `ID` IN (453339, 453340);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(453340, 0, 0, 0, -8196.3, 745.3, 78.4, 1.9502, 0),     -- Teleport: Stormwind -> Stormwind Embassy
(453339, 0, 0, 1, 1557.15, -4216.37, 54.1, 3.0082, 0);  -- Teleport: Orgrimmar -> Orgrimmar embassy

-- Quest relations.
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((221888, 79202), (221898, 79203), (221900, 79204), (221890, 81886), (221890, 81888), (133362, 81887), (133407, 81889));
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(221888, 79202, 0), (221898, 79203, 0), (221900, 79204, 0), (221890, 81886, 0), (221890, 81888, 0), (133362, 81887, 0), (133407, 81889, 0);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((221889, 79202), (221900, 79203), (221890, 79204), (133362, 81886), (133407, 81888), (224806, 81887), (224807, 81889));
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(221889, 79202, 0), (221900, 79203, 0), (221890, 79204, 0), (133362, 81886, 0), (133407, 81888, 0), (224806, 81887, 0), (224807, 81889, 0);

-- The chain (79202 follows 79200: its predecessor is 79201 or the hunter's 83328, and PrevQuestID names one quest).
DELETE FROM `quest_template_addon` WHERE `ID` IN (79202, 79203, 79204, 81886, 81887, 81888, 81889);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(79202, 79200), (79203, 79202), (79204, 79203), (81886, 79204), (81887, 81886), (81888, 79204), (81889, 81888);

-- Ambassador Moorgard (phase 10275 in the Stormwind Embassy) is seen by the allied races of that phase's condition; the
-- Alliance earthen (race 85, race mask 262144) see him too: an alternative condition group.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 10275 AND `SourceEntry` = 0 AND `ElseGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 10275, 0, 0, 1, 16, 0, 262144, 0, 0, 0, 0, 0, '', 'Player is race Earthen (Alliance)');

-- 79202: the Awakened Machinist spars on its gossip option (Zygor `Select "Let's spar!" |gossip 122263`): it turns hostile and
-- attacks the player, cannot drop below 10% health, and at 30% or less gives that player credit 222871, turns friendly again
-- and evades (back to its spawn point, full health). Event-driven (gossip select, damage taken): SMART_EVENT_UPDATE-style
-- timers are not relied on for this map.
DELETE FROM `gossip_menu` WHERE `MenuID` = 90530;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (90530, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 90530;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(90530, 122263, 0, 0, 'Let''s spar!', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 227273;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (227273, 90530, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (227273, 221898, 221890);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(227273, 0, 0, 1, '', 62, 0, 100, 0, 90530, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - On gossip option 0 selected - close gossip'),
(227273, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 14, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - Linked - set faction hostile'),
(227273, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 42, 0, 10, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - Linked - cannot drop below 10% health'),
(227273, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - Linked - attack the invoker'),
(227273, 0, 4, 5, '', 32, 0, 100, 0, 0, 999999999, 0, 0, 0, '', 33, 222871, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - On damaged at 30% health or less - credit 222871 to the attacker (79202)'),
(227273, 0, 5, 6, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - Linked - restore the template faction (friendly)'),
(227273, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 24, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Awakened Machinist - Linked - evade (reset)'),
-- 79203 'Golem Awakened' 223284 (optional objective) and 79204 'Meet Dawn in the Awakening Vestibule' 223288: a player moving
-- within 16 yd in line of sight of the NPC (as the item-671 credits).
(221898, 0, 0, 0, '', 10, 0, 100, 0, 2, 16, 1000, 1000, 0, '', 33, 223284, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Speaker Kuldas - Out of combat LOS - credit 223284 to the invoker (79203)'),
(221890, 0, 0, 0, '', 10, 0, 100, 0, 2, 16, 1000, 1000, 0, '', 33, 223288, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Dawn - Out of combat LOS - credit 223288 to the invoker (79204)');

-- The spar credit fires only at 30% health or less (the machinist itself, ConditionTarget 1; CONDITION_HP_PCT, 4 = <=).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 5 AND `SourceEntry` = 227273 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 5, 227273, 0, 0, 38, 1, 30, 4, 0, 0, 0, 0, '', 'Awakened Machinist damaged - its health is 30% or less');
