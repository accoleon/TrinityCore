-- Preternatural Antivenom 1295775 (healer trinket): the heal proc at the client data's procs per minute, and the ally's buff on damage taken.

DELETE FROM `spell_proc` WHERE `SpellId` IN (1295775, 1305846);
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(1295775, 2, 2, 100),
(1305846, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1295775, 1305846);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1295775, 'spell_item_preternatural_antivenom'),
(1305846, 'spell_item_preternatural_antivenom_buff');
