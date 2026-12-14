-- Restoration Druid Keeper of the Grove: Grove Guardians treants, Dream Bloom, Sylvan Beckoning dryads
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_grove_guardians','spell_dru_dream_bloom','spell_dru_grove_single_heal','spell_dru_sylvan_beckoning','spell_dru_cenarius_might','spell_dru_dryad_tranquility');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(18562,'spell_dru_grove_guardians'),
(48438,'spell_dru_grove_guardians'),
(434141,'spell_dru_dream_bloom'),
(422090,'spell_dru_grove_single_heal'),
(142421,'spell_dru_grove_single_heal'),
(1264664,'spell_dru_grove_single_heal'),
(1264659,'spell_dru_dryad_tranquility'),
(1264614,'spell_dru_sylvan_beckoning'),
(455797,'spell_dru_cenarius_might');

UPDATE `creature_template` SET `ScriptName`='npc_dru_grove_guardian' WHERE `entry`=54983;
UPDATE `creature_template` SET `ScriptName`='npc_dru_sylvan_dryad' WHERE `entry`=255261;
