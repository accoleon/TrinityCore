-- Dark Harvest 1257065: the damage reaches only enemies carrying the warlock's Agony, Corruption, Wither or Unstable Affliction.
-- Lively Totems 445034: a Restoration shaman's talent does not summon the Enhancement Searing Totem 458101.
-- Hack and Slash 383877: only Rampage's first strike rolls the Raging Blow charge refund.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_dark_harvest_damage','spell_sha_lively_totems_restoration','spell_warr_hack_and_slash');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1257065,'spell_warl_dark_harvest_damage'),
(445034,'spell_sha_lively_totems_restoration'),
(383877,'spell_warr_hack_and_slash');

-- Nightfall 264571 (two stacks): Shadow Bolt spends one stack, not the whole aura (PROC_ATTR_REQ_SPELLMOD | PROC_ATTR_USE_STACKS_FOR_CHARGES).
DELETE FROM `spell_proc` WHERE `SpellId`=264571;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(264571,0,5,0x00800001,0,0,0,0,0x4,0,0x1,0,0x18,0,0,0,0,0);
