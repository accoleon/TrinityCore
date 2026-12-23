-- Domus Penumbra (86510) at Howling Ridge, Voidstorm: the talk option of Void Researcher Anomander, the bones and the
-- meat to click, Riftwalker Malloril and Innkeeper Hospitus, so that the four objectives a player has to do are credited.

-- The positions of the four new spawns are the points the quest guides name, on the server's floor there; the
-- orientations are estimated.
DELETE FROM `creature` WHERE `guid` BETWEEN 99893100 AND 99893102;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99893100, 242259, 2771, 0, 0, '0', 0, 0, 0, -1, 0, 0, 907.34, -447.09, -123.95, 0, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99893101, 235703, 2771, 0, 0, '0', 0, 0, 0, -1, 0, 0, 959.56, -398.26, -133.53, 4.7, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99893102, 235701, 2771, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1033.47, -603.76, -112.58, 2.2, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

DELETE FROM `gameobject` WHERE `guid` = 99872100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99872100, 516728, 2771, 0, 0, '0', 0, 0, 0, -1, 957.52, -407.42, -133.64, 0, 0, 0, 0, 1, 10, 255, 1, '', NULL, 0);

-- Anomander talks, Malloril is the flight master, Hospitus the innkeeper; the bones take a click.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 248328;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 | 8192 WHERE `entry` = 235703;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 | 65536, `AIName` = 'SmartAI' WHERE `entry` = 235701;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 242259;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (42172, 38573, 38644);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(42172, 16777215, 0),
(38573, 16777215, 0),
(38644, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (42172, 38573, 38644);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(42172, 138232, 0, 0, '<Inquire about Anomander''s research.>', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66527),
(38573, 134649, 0, 2, 'Show me where I can fly.', 12271, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66527),
(38644, 132869, 0, 5, 'Bind your hearthstone to this inn.', 2822, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66527);

DELETE FROM `creature_template_gossip` WHERE (`CreatureID`, `MenuID`) IN ((248328, 42172), (235703, 38573), (235701, 38644));
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(248328, 42172, 66527),
(235703, 38573, 66527),
(235701, 38644, 66527);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (248328, 235701);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(248328, 0, 0, 1, '', 62, 0, 100, 0, 42172, 0, 0, 0, 0, '', 33, 259107, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Void Researcher Anomander - On research option selected - credit the talk'),
(248328, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Void Researcher Anomander - Linked - close gossip'),
(235701, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 153, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Innkeeper Hospitus - On gossip opened - credit the talk');

-- The bones: the click throws one, and the throw's own effect credits the portal objective.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 242259;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(242259, 1229729, 1, 0);

-- Each is offered while the quest is taken and its own objective is not complete.
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 42172) OR (`SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 242259)
 OR (`SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` = 516728);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 42172, 0, 0, 0, 47, 0, 86510, 8, 0, 0, 0, 0, '', 'Anomander gossip: Domus Penumbra taken'),
(15, 42172, 0, 0, 0, 48, 0, 469420, 0, 0, 0, 0, 0, '', 'Anomander gossip: not yet talked to'),
(18, 242259, 1229729, 0, 0, 47, 0, 86510, 8, 0, 0, 0, 0, '', 'Well-Gnawed Bones: Domus Penumbra taken'),
(18, 242259, 1229729, 0, 0, 48, 0, 457837, 0, 0, 0, 0, 0, '', 'Well-Gnawed Bones: portal not yet established'),
(32, 8, 516728, 0, 0, 47, 0, 86510, 8, 0, 0, 0, 0, '', 'Fresh Meat - Domus Penumbra taken'),
(32, 8, 516728, 0, 0, 48, 0, 457838, 0, 0, 0, 0, 0, '', 'Fresh Meat - flight master not yet aided');
