-- Blightfall talent 1271974 (effect 2 proc-triggers buff 1271975, "Blightfall is available", which overrides Dark Transformation 1233448 with
-- Blightfall 1271967): the DB2 has no class mask, so the generated proc fired on every cast. Restrict it to Dark Transformation
-- (SpellClassOptions of 1233448: family 15, SpellClassMask3 32 = SpellFamilyMask2 0x20). ProcFlags2 4 = CAST_SUCCESSFUL, SpellPhaseMask 1 = cast.
-- Blightfall 1271967: consumes the caster's plagues on each enemy hit and erupts their remaining damage

DELETE FROM `spell_proc` WHERE `SpellId`=1271974;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `DisableEffectsMask`) VALUES
(1271974, 15, 32, 4, 7, 1, 3);

DELETE FROM `spell_script_names` WHERE `spell_id`=1271967;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1271967, 'spell_dk_blightfall');
