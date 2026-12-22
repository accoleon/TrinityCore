-- Earth Elemental 198103 summons its elemental and carries Primordial Bond 1279819; Spiritwalker's Momentum 443425 lengthens
-- Spiritwalker's Grace on a successful cast; Shroud of Concealment 115834 leaves members out of its radius.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_earth_elemental','spell_sha_spiritwalkers_momentum','spell_rog_shroud_of_concealment');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(198103,'spell_sha_earth_elemental'),
(443425,'spell_sha_spiritwalkers_momentum'),
(115834,'spell_rog_shroud_of_concealment');

DELETE FROM `spell_proc` WHERE `SpellId` = 443425;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(443425,0,11,0,0,0,0,0,4,0,1,0,0,0,0,100,0,0);
