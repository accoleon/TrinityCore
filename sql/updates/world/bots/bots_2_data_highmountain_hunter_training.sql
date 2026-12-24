-- A hunting training quest: kills of the training beasts and a click on the set traps give "Hunting Skill" through the
-- client's credit spells, and the quest's script turns each full skill bar into that level's credit. Which beast casts
-- which of the credit spells is a reconstruction.

DELETE FROM `quest_template_addon` WHERE `ID`=40216;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES (40216, 'quest_a_hunter_at_heart');

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_hunting_skill_credit';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192396, 'spell_hunting_skill_credit'),
(192535, 'spell_hunting_skill_credit'),
(195713, 'spell_hunting_skill_credit'),
(196679, 'spell_hunting_skill_credit'),
(196680, 'spell_hunting_skill_credit'),
(196761, 'spell_hunting_skill_credit'),
(212840, 'spell_hunting_skill_credit');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (96146, 99481, 99571);

-- Poorly Set Trap: spell-clickable on the quest, despawns when its "Fixing" cast lands. Its faction is hostile to every
-- player: immune to players and NPCs, so it neither attacks nor is attacked, and interactable while hostile.
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768, `unit_flags2`=16384, `AIName`='SmartAI' WHERE `entry`=97341;

-- Skittish Doe: no gossip hello; its death counts through KillCredit1.
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~3, `AIName`='' WHERE `entry`=94238;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=97341;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (97341, 192535, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=97341;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `Comment`) VALUES
(18, 97341, 192535, 9, 40216, 'Poorly Set Trap - spell click only on the hunting training quest');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (96146, 97341, 99481, 99571);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(96146, 0, 0, 6, 0, 11, 196680, 2, 1, 'Bristlefur Bear - On death - Cast Hunting Skill credit (10)'),
(97341, 0, 0, 8, 192535, 41, 1000, 0, 1, 'Poorly Set Trap - On spellhit Fixing - Despawn'),
(99481, 0, 0, 6, 0, 11, 196679, 2, 1, 'Pinerock Stalker - On death - Cast Hunting Skill credit (5)'),
(99571, 0, 0, 6, 0, 11, 196680, 2, 1, 'Insatiable Bristlefur - On death - Cast Hunting Skill credit (10)');
