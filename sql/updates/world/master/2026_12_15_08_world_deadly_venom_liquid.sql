-- Deadly Venom 1297338, the venom liquid's periodic damage (LiquidType 1294 -> 1315732): a share of maximum health per tick.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_deadly_venom_liquid';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1297338,'spell_deadly_venom_liquid');
