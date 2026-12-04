-- The Venomous Abyss: The Lost Explorers (DungeonEncounter 3497) and Vashnik the Malignant (3455) run their own boss
-- scripts. Mor'zahi, Hoji and the Creepy Statues are placed by the encounter at the pull and are hostile; the Bouncy
-- Mushrooms and the Useless Junk are left by Trader Gebbo's throws; the venom Vashnik draws with Imbibe is hostile.
UPDATE `creature_template` SET `ScriptName`='boss_lost_explorer' WHERE `entry` IN (261835,261843,261848);
UPDATE `creature_template` SET `ScriptName`='npc_lost_explorers_morzahi', `faction`=16 WHERE `entry`=261584;
UPDATE `creature_template` SET `ScriptName`='npc_lost_explorers_hoji', `faction`=16 WHERE `entry`=262030;
UPDATE `creature_template` SET `ScriptName`='npc_lost_explorers_creepy_statue', `faction`=16 WHERE `entry`=264706;
UPDATE `creature_template` SET `ScriptName`='npc_lost_explorers_thrown_object' WHERE `entry` IN (268045,270001,270069);
UPDATE `creature_template` SET `ScriptName`='boss_vashnik_the_malignant' WHERE `entry`=259181;
UPDATE `creature_template` SET `ScriptName`='npc_vashnik_venom', `faction`=16 WHERE `entry` IN (259408,261679,260905);

-- Vashnik carried a health modifier of 1: a Normal kill lasts 115-135 s on Warcraft Logs, against 96-110 s for the
-- three explorers together (335 + 365 + 395).
UPDATE `creature_template_difficulty` SET `HealthModifier`=1300 WHERE `Entry`=259181 AND `DifficultyID`=0;

DELETE FROM `spell_script_names` WHERE `spell_id`=1280935 AND `ScriptName`='spell_vashnik_dripping_fangs';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1280935,'spell_vashnik_dripping_fangs');
