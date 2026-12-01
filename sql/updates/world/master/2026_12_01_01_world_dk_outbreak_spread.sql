-- Outbreak 77575 casts 196780, which spreads Virulent Plague 191587 to the enemies around the cast target.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_outbreak','spell_dk_outbreak_aoe');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77575,'spell_dk_outbreak'),
(196780,'spell_dk_outbreak_aoe');
