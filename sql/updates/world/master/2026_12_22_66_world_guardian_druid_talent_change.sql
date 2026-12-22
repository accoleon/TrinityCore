-- Bear Form and Fury of Nature follow their talents when these are applied after them.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_bear_form_talent_change';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (370695,'spell_dru_bear_form_talent_change'),(429533,'spell_dru_bear_form_talent_change');
