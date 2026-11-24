-- Item 1170: Tower of Radiance 231642 (Holy spec passive, dummy aura e0) grants 1 Holy Power through 88852 on every Flash of Light
-- 19750 (SpellFamilyMask0 0x40000000) / Holy Light 82326 (SpellFamilyMask2 0x400) cast: cast phase, so once per cast.
DELETE FROM `spell_script_names` WHERE `spell_id` = 231642 AND `ScriptName` = 'spell_pal_tower_of_radiance';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(231642, 'spell_pal_tower_of_radiance');

DELETE FROM `spell_proc` WHERE `SpellId` = 231642;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(231642, 0, 10, 0x40000000, 0, 0x400, 0, 0x4000, 0, 0, 1, 0, 0, 0, 0, 100, 0, 0);
