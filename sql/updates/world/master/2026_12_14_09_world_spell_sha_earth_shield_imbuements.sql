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
-- Nature's Swiftness 378081 / Ancestral Swiftness 443454: the spell that consumes the buff grants the Stormstream Totem
-- (1267120), not the activation.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_stormstream_totem_swiftness', 'spell_sha_swiftness_stormstream');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(378081, 'spell_sha_swiftness_stormstream'),
(443454, 'spell_sha_swiftness_stormstream');
-- Nature's Swiftness 378081: the next spell its modifiers change consumes the charge (as Ancestral Swiftness 443454's row);
-- an add-percent-modifier aura gets no proc entry by default, so the buff never dropped.
DELETE FROM `spell_proc` WHERE `SpellId` = 378081;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(378081, 0, 11, 0, 0, 0, 0, 0, 0, 7, 1, 0, 8, 0, 0, 0, 0, 0);
