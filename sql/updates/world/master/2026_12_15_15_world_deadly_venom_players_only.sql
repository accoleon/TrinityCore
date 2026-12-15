-- Deadly Venom 1315732, the venom liquid's contact aura (LiquidType 1294): it holds on players only.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_deadly_venom_liquid_contact';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1315732,'spell_deadly_venom_liquid_contact');
