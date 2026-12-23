-- Earth Elemental 198103 summons its elemental and carries Primordial Bond 1279819; Spiritwalker's Momentum 443425 lengthens
-- Spiritwalker's Grace on a successful cast; Shroud of Concealment 115834 leaves members out of its radius.

DELETE FROM `spell_proc` WHERE `SpellId`=443425;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags2`, `SpellPhaseMask`, `Chance`) VALUES
(443425, 11, 4, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (115834, 198103, 443425);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115834, 'spell_rog_shroud_of_concealment'),
(198103, 'spell_sha_earth_elemental'),
(443425, 'spell_sha_spiritwalkers_momentum');
