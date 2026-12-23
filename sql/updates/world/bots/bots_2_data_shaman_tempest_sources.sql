-- 1264688 Descending Skies: a successful Ascendance cast (class mask flag 3 0x40: 114050, 114051) upgrades the next
-- Lightning Bolt to Tempest (454015); the client data's cast-successful proc has no class mask and fires off every cast.
-- 454009 Tempest: the Elemental side procs on a successful cast; the script rolls once per Maelstrom the cast spent.
-- 455129 Awakening Storms: its effect 0 upgrade is the Enhancement side and procs from a successful Stormstrike or
-- Windstrike cast (class mask flag 1 0x10, flag 3 0x10000) at the client data's procs per minute; the Elemental side
-- is its effect 2 label modifier, which raises 454009's per-Maelstrom chance.
-- 191634 Stormkeeper: its cast-time and damage modifiers have no proc entry in the client data, so nothing spent the
-- buff; a Lightning Bolt or Chain Lightning the modifiers applied to spends one stack at its cast.

DELETE FROM `spell_proc` WHERE `SpellId` IN (191634, 454009, 455129, 1264688);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(191634, 11, 0, 0, 65536, 0, 1, 24, 100),
(454009, 11, 0, 0, 0, 4, 1, 0, 100),
(455129, 11, 16, 65536, 0, 4, 1, 0, 0),
(1264688, 11, 0, 64, 0, 4, 1, 0, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=454009;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((191634, 'spell_sha_stormkeeper_stacks'), (452201, 'spell_sha_tempest_consume_override'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(191634, 'spell_sha_stormkeeper_stacks'),
(452201, 'spell_sha_tempest_consume_override'),
(454009, 'spell_sha_tempest_maelstrom_spent');
