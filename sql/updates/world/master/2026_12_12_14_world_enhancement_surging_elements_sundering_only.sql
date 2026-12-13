-- 382042 Surging Elements: effect 1 (proc trigger of the haste 382043) carries no class mask and the client data's
-- proc type fires it on every cast, which keeps the haste up the whole fight. spell_sha_sundering_totemic grants the
-- haste and the Maelstrom Weapon on each Sundering 197214 cast, so the proc effect is disabled.
DELETE FROM `spell_proc` WHERE `SpellId`=382042;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(382042, 0, 11, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x2, 0, 0, 0, 0);
