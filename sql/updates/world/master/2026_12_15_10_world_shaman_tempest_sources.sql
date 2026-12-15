-- 1264688 Descending Skies: a successful Ascendance cast (class mask flag 3 0x40: 114050, 114051) upgrades the next
-- Lightning Bolt to Tempest (454015); the client data's cast-successful proc has no class mask and fires off every cast.
-- 454009 Tempest: the Elemental side procs on a successful cast; the script rolls once per Maelstrom the cast spent.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1264688,454009);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1264688,0,11,0x0,0x0,0x0,0x40,0x0,0x4,0x0,0x1,0x0,0x0,0,0,100,0,0),
(454009,0,11,0x0,0x0,0x0,0x0,0x0,0x4,0x0,0x1,0x0,0x0,0,0,100,0,0);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_tempest_maelstrom_spent','spell_sha_tempest_consume_override');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(454009,'spell_sha_tempest_maelstrom_spent'),
(452201,'spell_sha_tempest_consume_override');
