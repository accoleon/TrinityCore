-- Dark Harvest 1257065: the damage reaches only enemies carrying the warlock's Agony, Corruption, Wither or Unstable Affliction.
-- Lively Totems 445034: a Restoration shaman's talent does not summon the Enhancement Searing Totem 458101.
-- Hack and Slash 383877: only Rampage's first strike rolls the Raging Blow charge refund.
-- Nightfall 264571 (two stacks): Shadow Bolt spends one stack, not the whole aura (PROC_ATTR_REQ_SPELLMOD | PROC_ATTR_USE_STACKS_FOR_CHARGES).

DELETE FROM `spell_proc` WHERE `SpellId`=264571;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags2`, `SpellPhaseMask`, `AttributesMask`) VALUES
(264571, 5, 8388609, 4, 1, 24);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (383877, 445034, 1257065);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(383877, 'spell_warr_hack_and_slash'),
(445034, 'spell_sha_lively_totems_restoration'),
(1257065, 'spell_warl_dark_harvest_damage');
