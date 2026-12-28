-- Core Collapse (92662), the defense of the Singularity Anchor.
-- Riftblade Maella hands over four of Maella's Stormarion Cores with the quest; a spell click on each Defense Position 253137,
-- 254415, 254416, 254417 (Zygor's four points) places a defense: 1256632 gives credit 252740, and SmartAI the position's own hidden objective, which
-- also hides the click from a player who used it.
-- The Singularity Stabilization Tools 605194 give credit 252741 and summon Lysikas 253112, whose script
-- (scripts/QuelThalas/zone_voidstorm.cpp) runs the attack: void attackers and Stormarion Artificers cross the bridge until the progress bar is full.
-- Credits of the bar: 8200092 gives 252742 (3%), 255954 gives 255955 (10%) by its template, 255963 the same.
-- Estimates: the cores at the accept, the attacker's look (a Voidstorm voidwalker) and its health.

UPDATE `quest_template` SET `StartItem`=260590 WHERE `ID`=92662;

INSERT INTO `quest_template_addon` (`ID`, `ProvidedItemCount`) VALUES
(92662, 4)
ON DUPLICATE KEY UPDATE `ProvidedItemCount`=VALUES(`ProvidedItemCount`);

DELETE FROM `creature` WHERE `guid` IN (99577010, 99577011, 99577012, 99577013);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99577010, 253137, 2771, 0, 0, 1016.5, 1592.6, -233.3, 4.4, 120, 0, 0),
(99577011, 254415, 2771, 0, 0, 1027.4, 1580.4, -232.4, 4.4, 120, 0, 0),
(99577012, 254416, 2771, 0, 0, 1011.1, 1577.3, -231, 4.4, 120, 0, 0),
(99577013, 254417, 2771, 0, 0, 1000.2, 1591.6, -232.5, 4.4, 120, 0, 0);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `KillCredit1`=252740, `AIName`='SmartAI' WHERE `entry` IN (253137, 254415, 254416, 254417);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (253137, 254415, 254416, 254417);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(253137, 1256632, 1, 0),
(254415, 1256632, 1, 0),
(254416, 1256632, 1, 0),
(254417, 1256632, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (253137, 254415, 254416, 254417) AND `SourceEntry`=1256632;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 253137, 1256632, 0, 0, 47, 0, 92662, 8, 0, '', 'Defense Position - while Core Collapse is incomplete'),
(18, 253137, 1256632, 0, 0, 48, 0, 466329, 0, 0, '', 'Defense Position - while the player has placed no defense here'),
(18, 254415, 1256632, 0, 0, 47, 0, 92662, 8, 0, '', 'Defense Position - while Core Collapse is incomplete'),
(18, 254415, 1256632, 0, 0, 48, 0, 466330, 0, 0, '', 'Defense Position - while the player has placed no defense here'),
(18, 254416, 1256632, 0, 0, 47, 0, 92662, 8, 0, '', 'Defense Position - while Core Collapse is incomplete'),
(18, 254416, 1256632, 0, 0, 48, 0, 466331, 0, 0, '', 'Defense Position - while the player has placed no defense here'),
(18, 254417, 1256632, 0, 0, 47, 0, 92662, 8, 0, '', 'Defense Position - while Core Collapse is incomplete'),
(18, 254417, 1256632, 0, 0, 48, 0, 466332, 0, 0, '', 'Defense Position - while the player has placed no defense here');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (253137, 254415, 254416, 254417);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(253137, 0, 0, 0, 73, 33, 253137, 7, 'Defense Position - On spell click - Kill credit of this position'),
(254415, 0, 0, 0, 73, 33, 254415, 7, 'Defense Position - On spell click - Kill credit of this position'),
(254416, 0, 0, 0, 73, 33, 254416, 7, 'Defense Position - On spell click - Kill credit of this position'),
(254417, 0, 0, 0, 73, 33, 254417, 7, 'Defense Position - On spell click - Kill credit of this position');

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI', `ScriptName`='' WHERE `entry`=605194;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=605194;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(605194, 1, 0, 1, 64, 33, 252741, 7, 'Singularity Stabilization Tools - On use - Kill credit Begin stabilization'),
(605194, 1, 1, 0, 61, 134, 1261887, 7, 'Singularity Stabilization Tools - Linked - The user summons Lysikas');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=605194 AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 605194, 1, 0, 47, 0, 92662, 8, 0, '', 'Singularity Stabilization Tools - while Core Collapse is incomplete'),
(22, 1, 605194, 1, 0, 48, 0, 465389, 0, 4, '', 'Singularity Stabilization Tools - with the four defenses placed');

DELETE FROM `spell_target_position` WHERE `ID`=1261887;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1261887, 0, 0, 2771, 1034.5, 1636.5, -234.9, 4.4);

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_voidstorm_core_collapse_lysikas' WHERE `entry`=253112;

UPDATE `creature_template` SET `faction`=14, `KillCredit1`=255955 WHERE `entry` IN (255954, 255963);

UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (255954, 255963) AND `DifficultyID`=0;

DELETE FROM `creature_template` WHERE `entry`=8200092;
INSERT INTO `creature_template` (`entry`, `KillCredit1`, `name`, `femaleName`, `IconName`, `faction`, `unit_class`, `type`, `VerifiedBuild`) VALUES
(8200092, 252742, 'Void Attacker', '', '', 14, 1, 3, 0);

DELETE FROM `creature_template_model` WHERE `CreatureID`=8200092;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(8200092, 0, 130547, 1, 1, 0);

DELETE FROM `creature_template_difficulty` WHERE `Entry`=8200092;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`) VALUES
(8200092, 0, 3321, 11, 0.5);
