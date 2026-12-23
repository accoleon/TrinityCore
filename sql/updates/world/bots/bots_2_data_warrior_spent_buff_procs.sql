-- Collateral Damage 334783 and Opportunist 456120 carry only spell modifiers, so no proc data is generated for them and the
-- scripts that spend them (spell_warr_collateral_damage_buff, spell_warr_opportunist_buff) never run: damage done by a melee
-- ability; the scripts name the abilities. Collateral Damage goes on its ability's hit. Opportunist goes when the Overpower is finished:
-- its critical strike damage bonus is read at each hit, the second target's of Sweeping Strikes included.

DELETE FROM `spell_proc` WHERE `SpellId` IN (334783, 456120);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(334783, 4, 1, 2, 100),
(456120, 4, 1, 4, 100);
