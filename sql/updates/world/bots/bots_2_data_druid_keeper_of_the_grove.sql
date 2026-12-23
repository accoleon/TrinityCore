-- Restoration Druid Keeper of the Grove: Grove Guardians treants, Dream Bloom, Sylvan Beckoning dryads

UPDATE `creature_template` SET `ScriptName`='npc_dru_grove_guardian' WHERE `entry`=54983;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_dru_sylvan_dryad' WHERE `entry`=255261;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (142421, 422090, 434141, 455797, 1264614, 1264659, 1264664);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_grove_guardians' AND `spell_id` IN (18562, 48438);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(18562, 'spell_dru_grove_guardians'),
(48438, 'spell_dru_grove_guardians'),
(142421, 'spell_dru_grove_single_heal'),
(422090, 'spell_dru_grove_single_heal'),
(434141, 'spell_dru_dream_bloom'),
(455797, 'spell_dru_cenarius_might'),
(1264614, 'spell_dru_sylvan_beckoning'),
(1264659, 'spell_dru_dryad_tranquility'),
(1264664, 'spell_dru_grove_single_heal');
