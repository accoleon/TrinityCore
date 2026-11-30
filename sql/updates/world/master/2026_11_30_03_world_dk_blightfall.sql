-- Blightfall talent 1271974 (effect 2 proc-triggers buff 1271975, "Blightfall is available", which overrides Dark Transformation 1233448 with
-- Blightfall 1271967): the DB2 has no class mask, so the generated proc fired on every cast. Restrict it to Dark Transformation
-- (SpellClassOptions of 1233448: family 15, SpellClassMask3 32 = SpellFamilyMask2 0x20). ProcFlags2 4 = CAST_SUCCESSFUL, SpellPhaseMask 1 = cast.
DELETE FROM `spell_proc` WHERE `SpellId`=1271974;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1271974,0,15,0,0,32,0,0,4,7,1,0,0,3,0,0,0,0);

-- Blightfall 1271967: consumes the caster's plagues on each enemy hit and erupts their remaining damage
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dk_blightfall';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1271967,'spell_dk_blightfall');
