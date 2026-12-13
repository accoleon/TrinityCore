-- Enhancement Feral Spirit 469314: Sundering summons Fire Feral Spirits (Molten Weapon 224125), Doom Winds Nature
-- Feral Spirits (Crackling Surge 224127). Procs on a successful cast (the client data's ProcFlags2); the script picks
-- the two spells.
DELETE FROM `spell_script_names` WHERE `spell_id` = 469314 AND `ScriptName` = 'spell_sha_feral_spirit_elemental';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(469314, 'spell_sha_feral_spirit_elemental');

DELETE FROM `spell_proc` WHERE `SpellId` = 469314;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(469314, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x4, 0x0, 0x1, 0x0, 0x0, 0x0, 0, 100, 0, 0);
