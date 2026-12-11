-- Void Shield (Power Word: Shield upgraded by Master the Darkness) and Shadow Mend apply Atonement to the allies they hit.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_pri_atonement_effect' AND `spell_id` IN (1253593,186263);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1253593,'spell_pri_atonement_effect'),
(186263,'spell_pri_atonement_effect');
