-- Enhancement: Surging Totem's Tremor 455622 (at once and every 6 sec through 455593), Earthsurge's Tremor and
-- Splitstream's Sundering 467283 (a scripted copy's effectiveness), Whirling Earth and Whirling Fire, Primal Catalyst,
-- Totemic Momentum, Elemental Assault, Surging Elements, Searing Volley 458147, Primordial Storm's Lightning strike
-- 1218118 (its Lightning Bolt and the Maelstrom Weapon spend) and the 12.1 class set 4pc Short Circuit.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
    (444995, 'spell_sha_surging_totem_tremor'),
    (455593, 'spell_sha_surging_totem_periodic'),
    (455622, 'spell_sha_cast_effectiveness'),
    (467283, 'spell_sha_cast_effectiveness'),
    (60103, 'spell_sha_cast_effectiveness'),
    (197214, 'spell_sha_sundering_totemic'),
    (467283, 'spell_sha_sundering_totemic'),
    (60103, 'spell_sha_lava_lash_totemic'),
    (17364, 'spell_sha_stormstrike_elemental_assault'),
    (458147, 'spell_sha_searing_volley'),
    (333974, 'spell_sha_fire_nova_short_circuit'),
    (187874, 'spell_sha_crash_lightning_short_circuit'),
    (1218118, 'spell_sha_primordial_lightning'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(444995, 'spell_sha_surging_totem_tremor'),
(455593, 'spell_sha_surging_totem_periodic'),
(455622, 'spell_sha_cast_effectiveness'),
(467283, 'spell_sha_cast_effectiveness'),
(60103, 'spell_sha_cast_effectiveness'),
(197214, 'spell_sha_sundering_totemic'),
(467283, 'spell_sha_sundering_totemic'),
(60103, 'spell_sha_lava_lash_totemic'),
(17364, 'spell_sha_stormstrike_elemental_assault'),
(458147, 'spell_sha_searing_volley'),
(333974, 'spell_sha_fire_nova_short_circuit'),
(187874, 'spell_sha_crash_lightning_short_circuit'),
(1218118, 'spell_sha_primordial_lightning');

-- 1296628 (12.1 class set 4pc): the client data procs effect 1 (Short Circuit 1299991) on any harmful spell; the Fire
-- Nova scripts apply it, so both effects are disabled for the generic proc.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1296628);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1296628, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x3, 0, 0, 0, 0);
