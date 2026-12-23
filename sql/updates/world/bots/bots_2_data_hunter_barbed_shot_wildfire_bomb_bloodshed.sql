-- Hunter: Barbed Shot 217200 grants its Focus regeneration 246152; Wildfire Bomb 259495 explodes on its target
-- (265157 and the 269747 burn within its radius); Bloodshed 321530 makes the pet cast 321538.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (259495, 321530);
DELETE FROM `spell_script_names` WHERE `spell_id`=217200 AND `ScriptName`='spell_hun_barbed_shot';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(217200, 'spell_hun_barbed_shot'),
(259495, 'spell_hun_wildfire_bomb'),
(321530, 'spell_hun_bloodshed');
