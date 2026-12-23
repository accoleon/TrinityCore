-- Tower of Radiance 231642 (Holy spec passive, dummy aura e0) grants 1 Holy Power through 88852 on every Flash of Light
-- 19750 (SpellFamilyMask0 0x40000000) / Holy Light 82326 (SpellFamilyMask2 0x400) cast: cast phase, so once per cast.

DELETE FROM `spell_proc` WHERE `SpellId`=231642;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask2`, `ProcFlags`, `SpellPhaseMask`, `Chance`) VALUES
(231642, 10, 1073741824, 1024, 16384, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=231642;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(231642, 'spell_pal_tower_of_radiance');
