-- Liquid Luster 1295132: its periodic Lustrous Gleam 1295147 takes the potion's Versatility per stack.
DELETE FROM `spell_script_names` WHERE `spell_id`=1295132 AND `ScriptName`='spell_item_liquid_luster';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1295132,'spell_item_liquid_luster');
