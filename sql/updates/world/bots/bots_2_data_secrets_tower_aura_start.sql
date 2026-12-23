-- Potion of Shrouding 79528 applied to a player already standing in AreaTrigger 5994 (Mortwake's Tower top floor):
-- the client sends no entry packet, so the aura script runs the trigger's SmartTrigger for them.

DELETE FROM `spell_script_names` WHERE `spell_id`=79528;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(79528, 'spell_westfall_potion_of_shrouding');
