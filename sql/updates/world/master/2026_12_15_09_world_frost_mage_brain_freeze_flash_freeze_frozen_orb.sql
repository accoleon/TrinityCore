-- Frost Mage procs and Frozen Orb.
-- Flash Freeze 379993: its effect 1 (a dummy triggering Fingers of Frost 44544) has no class mask, so the generated
--   proc entry fired on every harmful spell. It procs on a Glacial Spike 199786 cast (SpellClassMask[3] 0x20).
-- Brain Freeze 190447: the talent has no proc data in the client; a Frostbolt 116 or Frostfire Bolt 431044 cast
--   (SpellClassMask[0] 0x1 | 0x20) procs it, spell_mage_brain_freeze_talent rolls effect 0's chance.
-- Brain Freeze 190446: its one charge is spent by a Flurry 44614 cast (SpellClassMask[1] 0x1000).
-- Frozen Orb 84714: areatrigger create properties 8661 runs at_mage_frozen_orb (the orb's flight and its 84721 ticks).
DELETE FROM `spell_proc` WHERE `SpellId` IN (379993, 190447, 190446);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(379993, 0, 3, 0x0, 0x0, 0x0, 0x20, 0x10000, 0, 0, 1, 0, 0, 0, 0, 100, 0, 0),
(190447, 0, 3, 0x21, 0x0, 0x0, 0x0, 0x10000, 0, 0, 1, 0, 0, 0, 0, 100, 0, 0),
(190446, 0, 3, 0x0, 0x1000, 0x0, 0x0, 0x10000, 0, 0, 1, 0, 0, 0, 0, 100, 0, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` = 190447 AND `ScriptName` = 'spell_mage_brain_freeze_talent';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(190447, 'spell_mage_brain_freeze_talent');

UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_mage_frozen_orb' WHERE `Id` = 8661 AND `IsCustom` = 0;
