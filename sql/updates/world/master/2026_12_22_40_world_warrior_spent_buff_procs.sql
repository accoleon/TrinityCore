-- Collateral Damage 334783 and Opportunist 456120 carry only spell modifiers, so no proc data is generated for them and the
-- scripts that spend them (spell_warr_collateral_damage_buff, spell_warr_opportunist_buff) never run: damage done by a melee
-- ability; the scripts name the abilities. Collateral Damage goes on its ability's hit. Opportunist goes when the Overpower is finished:
-- its critical strike damage bonus is read at each hit, the second target's of Sweeping Strikes included.
DELETE FROM `spell_proc` WHERE `SpellId` IN (334783,456120);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(334783, 0, 4, 0, 0, 0, 0, 0x0, 0x0, 0x1, 0x2, 0x0, 0x0, 0x0, 0, 100, 0, 0),
(456120, 0, 4, 0, 0, 0, 0, 0x0, 0x0, 0x1, 0x4, 0x0, 0x0, 0x0, 0, 100, 0, 0);
