-- Enhancement: Crash Lightning's weapon enhancement 1252415, Primordial Storm 1218047/1218090, Fire Nova from
-- Voltaic Blaze (Fire Nova 1260666, 12.1 set 2pc Burning Core 1299975), Surging Bolt from Totemic Rebound 445025 and
-- Whirling Air 453409 (granted by Surging Totem 444995 with Whirling Elements 445024).
-- 1252415: Stormstrike (mask1 0x10), Lava Lash (mask2 0x4) and Windstrike (mask3 0x10000) hits; ProcFlags, chance and
-- the 200 ms recovery come from the client data.
-- 445025: any damaging hit of the client data's proc flags (melee ability, harmful ability, harmful spell); RPPM from the
-- client data.
-- 453409: any harmful or helpful spell hit; the script picks the spells per specialization.

DELETE FROM `spell_proc` WHERE `SpellId` IN (445025, 453409, 1252415);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(445025, 0, 0, 0, 0, 0, 1, 2, 0),
(453409, 0, 0, 0, 0, 81920, 7, 2, 100),
(1252415, 11, 16, 4, 65536, 0, 5, 2, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (445025, 453409, 1218047, 1218090, 1252415, 1299975);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((444995, 'spell_sha_surging_totem_whirling_elements'), (470057, 'spell_sha_voltaic_blaze_fire_nova'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(444995, 'spell_sha_surging_totem_whirling_elements'),
(445025, 'spell_sha_totemic_rebound'),
(453409, 'spell_sha_whirling_air'),
(470057, 'spell_sha_voltaic_blaze_fire_nova'),
(1218047, 'spell_sha_primordial_storm_talent'),
(1218090, 'spell_sha_primordial_storm'),
(1252415, 'spell_sha_crash_lightning_weapon'),
(1299975, 'spell_sha_burning_core');
