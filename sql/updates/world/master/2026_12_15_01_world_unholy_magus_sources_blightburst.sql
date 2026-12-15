-- Unholy Death Knight: Magus of the Dead from Dark Transformation and Army of the Dead, Forbidden Knowledge's Dread Plague ghouls,
-- Blightburst on Putrefy, Reaping on Dark Transformation, Soul Reaper's Lesser Ghouls.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_putrefy_blightburst','spell_dk_dread_plague_forbidden_knowledge','spell_dk_dark_transformation_magus','spell_dk_army_of_the_dead_magus','spell_dk_soul_reaper_lesser_ghoul');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1277016,'spell_dk_putrefy_blightburst'),
(390220,'spell_dk_putrefy_blightburst'),
(1240996,'spell_dk_dread_plague_forbidden_knowledge'),
(1233448,'spell_dk_dark_transformation_magus'),
(42650,'spell_dk_army_of_the_dead_magus'),
(343294,'spell_dk_soul_reaper_lesser_ghoul');
