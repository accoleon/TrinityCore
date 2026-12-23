-- Lightforged Blessing 403460 and Brought to Light 1265595: the paladin group-heal cap and split script.
-- Brought to Light 1265549: "Killing an enemy that yields experience or honor"; its proc flag is PROC_FLAG_2_TARGET_DIES, which the
-- generated entry does not gate on experience or honor, so the row sets PROC_ATTR_REQ_EXP_OR_HONOR (0x1). Flags2 1 and chance 100 as DB2.

DELETE FROM `spell_proc` WHERE `SpellId`=1265549;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags2`, `AttributesMask`, `Chance`) VALUES
(1265549, 1, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (403460, 1265595);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(403460, 'spell_pal_group_heal_cap'),
(1265595, 'spell_pal_group_heal_cap');
