-- A rope ride from a bridge to a chest in the chasm below it: the clickable rappel point and its click, the targets
-- of the rope spells, the scripts, and the lines of the quest giver on the bridge.

DELETE FROM `creature` WHERE `guid`=99750001;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99750001, 116438, 1220, 7503, 7853, '0', 5110.9, 4194.6, 684.284, 1.79364, 120);

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=116438;
UPDATE `creature_template` SET `ScriptName`='npc_rappel_bungee_cord' WHERE `entry`=107405;
-- The anchor wears the rappel point's model where it stands: left interactible it takes the player's click.
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry`=107415;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=116438;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(116438, 213041, 1, 0);

-- The click: the quest taken and not complete, and not already on the rope.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=116438;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 116438, 213041, 0, 0, 47, 0, 42425, 8, 0, 0, 'Rappel Point: quest in progress'),
(18, 116438, 213041, 0, 0, 1, 0, 213041, 1, 0, 1, 'Rappel Point: not already on the rope');

-- The rope's summon lands at the anchor on the bridge; the rope visual ends on the summoned cord.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (213041, 213048);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 213041, 0, 0, 31, 0, 3, 107415, 0, 0, 'Rappel: at the rappel anchor'),
(13, 1, 213048, 0, 0, 31, 0, 3, 107405, 0, 0, 'Bungee Cord: the cord');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (213041, 213048);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(213041, 'spell_rappel_rope_aura'),
(213048, 'spell_rappel_bungee_cord');

DELETE FROM `quest_template_addon` WHERE `ID`=42425;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(42425, 'quest_going_down_going_up');

DELETE FROM `creature_text` WHERE `CreatureID`=94068;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(94068, 0, 0, 'This is perfectly safe! Oh, right... watch out for spiders down there. Whatever you do, don''t cut yourself down from the rope!', 14, 0, 100, 0, 0, 0, 111791, 5, 'Oren Windstrider: the player goes over the edge'),
(94068, 1, 0, 'Whoa... I didn''t expect the queen to show up... I''ll get you out of there. Hang on!', 14, 0, 100, 0, 0, 0, 111777, 5, 'Oren Windstrider: the queen arrives');
