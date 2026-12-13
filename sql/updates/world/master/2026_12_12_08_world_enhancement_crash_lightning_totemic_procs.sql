-- Enhancement: Crash Lightning's weapon enhancement 1252415, Primordial Storm 1218047/1218090, Fire Nova from
-- Voltaic Blaze (Fire Nova 1260666, 12.1 set 2pc Burning Core 1299975), Surging Bolt from Totemic Rebound 445025 and
-- Whirling Air 453409 (granted by Surging Totem 444995 with Whirling Elements 445024).
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
    (1252415, 'spell_sha_crash_lightning_weapon'),
    (1218047, 'spell_sha_primordial_storm_talent'),
    (1218090, 'spell_sha_primordial_storm'),
    (470057, 'spell_sha_voltaic_blaze_fire_nova'),
    (1299975, 'spell_sha_burning_core'),
    (445025, 'spell_sha_totemic_rebound'),
    (444995, 'spell_sha_surging_totem_whirling_elements'),
    (453409, 'spell_sha_whirling_air'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1252415, 'spell_sha_crash_lightning_weapon'),
(1218047, 'spell_sha_primordial_storm_talent'),
(1218090, 'spell_sha_primordial_storm'),
(470057, 'spell_sha_voltaic_blaze_fire_nova'),
(1299975, 'spell_sha_burning_core'),
(445025, 'spell_sha_totemic_rebound'),
(444995, 'spell_sha_surging_totem_whirling_elements'),
(453409, 'spell_sha_whirling_air');

-- 1252415: Stormstrike (mask1 0x10), Lava Lash (mask2 0x4) and Windstrike (mask3 0x10000) hits; ProcFlags, chance and
-- the 200 ms recovery come from the client data.
-- 445025: any damaging hit of the client data's proc flags (melee ability, harmful ability, harmful spell); RPPM from the
-- client data.
-- 453409: any harmful or helpful spell hit; the script picks the spells per specialization.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1252415, 445025, 453409);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1252415, 0, 11, 0x00000000, 0x00000010, 0x00000004, 0x00010000, 0x0, 0x0, 0x5, 0x2, 0x0, 0x0, 0x0, 0, 0, 0, 0),
(445025, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x0, 0x1, 0x2, 0x0, 0x0, 0x0, 0, 0, 0, 0),
(453409, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x14000, 0x0, 0x7, 0x2, 0x0, 0x0, 0x0, 0, 100, 0, 0);
