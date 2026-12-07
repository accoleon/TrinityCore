-- 378061 Arcane Hook (item 194891, quest 65752 'Arcane Annoyances'): pulls the hooked Feasting Wyrm down to the caster
DELETE FROM `spell_script_names` WHERE `spell_id`=378061 AND `ScriptName`='spell_azure_span_arcane_hook';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(378061, 'spell_azure_span_arcane_hook');
