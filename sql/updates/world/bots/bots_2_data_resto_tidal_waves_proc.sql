-- Tidal Waves 53390: a stack goes on the Healing Wave 77472 or Chain Heal 1064 its cast-time modifier applies to
-- (the spell's class mask: index 0 256 Chain Heal, index 2 65536 Healing Wave), one stack per cast, not the whole aura.
-- SpellFamilyName 11 (shaman) so the family mask is checked; AttributesMask 0x8 PROC_ATTR_REQ_SPELLMOD | 0x10 PROC_ATTR_USE_STACKS_FOR_CHARGES.
-- Tidal Waves 53390: a line per consumed stack (spells.shaman DEBUG).

UPDATE `spell_proc` SET `SchoolMask`=0, `SpellFamilyName`=11, `SpellFamilyMask0`=256, `AttributesMask`=24 WHERE `SpellId`=53390;

DELETE FROM `spell_script_names` WHERE `spell_id`=53390;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(53390, 'spell_sha_tidal_waves_buff_log');
