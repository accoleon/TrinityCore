-- Frost Mage procs and Frozen Orb.
-- Flash Freeze 379993: its effect 1 (a dummy triggering Fingers of Frost 44544) has no class mask, so the generated
-- proc entry fired on every harmful spell. The row turns the generic proc off; spell_mage_glacial_spike grants the
-- Fingers of Frost on the Glacial Spike cast.
-- Brain Freeze 190447: the talent has no proc data in the client; spell_mage_brain_freeze on Frostbolt 116 and
-- Frostfire Bolt 431044 rolls its effect 0 chance at the cast.
-- Brain Freeze 190446: its one charge is spent by a Flurry 44614 cast (SpellClassMask[1] 0x1000).
-- Frozen Orb 84714: areatrigger create properties 8661 runs at_mage_frozen_orb (the orb's flight and its 84721 ticks).

DELETE FROM `areatrigger_create_properties` WHERE `Id`=8661;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `TimeToTargetScale`, `Speed`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(8661, 0, 12740, 0, 24, 15000, 15, 8.5, 8.5, 'at_mage_frozen_orb', 40120);

DELETE FROM `spell_proc` WHERE `SpellId` IN (190446, 379993);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `ProcFlags`, `SpellPhaseMask`, `Chance`) VALUES
(190446, 3, 4096, 65536, 1, 100),
(379993, 3, 0, 0, 0, 0);

DELETE FROM `spell_script_names` WHERE `spell_id`=431044;
DELETE FROM `spell_script_names` WHERE `spell_id`=116 AND `ScriptName`='spell_mage_brain_freeze';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(116, 'spell_mage_brain_freeze'),
(431044, 'spell_mage_brain_freeze');
