-- Earth Shield 974 / 383648: the damage-taken heal 379; 974 on the shaman with Elemental Orbit becomes 383648.
-- Water Shield 52127 / Lightning Shield 192106: Instinctive Imbuements 1270350 applies the weapon imbuements and, with
-- Elemental Orbit, Earth Shield 383648.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_earth_shield_aura', 'spell_sha_earth_shield_elemental_orbit', 'spell_sha_instinctive_imbuements');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(974, 'spell_sha_earth_shield_aura'),
(383648, 'spell_sha_earth_shield_aura'),
(974, 'spell_sha_earth_shield_elemental_orbit'),
(52127, 'spell_sha_instinctive_imbuements'),
(192106, 'spell_sha_instinctive_imbuements');
