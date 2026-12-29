-- Earth Shield 974 / 383648: the damage-taken heal 379; 974 on the shaman with Elemental Orbit becomes 383648.
-- Water Shield 52127 / Lightning Shield 192106: Instinctive Imbuements 1270350 applies the weapon imbuements and, with
-- Elemental Orbit, Earth Shield 383648.
-- Nature's Swiftness 378081 / Ancestral Swiftness 443454: the spell that consumes the buff grants the Stormstream Totem
-- (1267120), not the activation.
-- Nature's Swiftness 378081: the next spell its modifiers change consumes the charge (as Ancestral Swiftness 443454's row);
-- an add-percent-modifier aura gets no proc entry by default, so the buff never dropped.

-- Earth Shield 974 / 383648: HitMask 1091 = normal, critical, blocked and absorbed hits. A hit absorbed whole heals too.

DELETE FROM `spell_proc` WHERE `SpellId` IN (974, 378081, 383648);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(378081, 11, 7, 1, 8);
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`) VALUES
(974, 1, 2, 1091),
(383648, 1, 2, 1091);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (974, 52127, 383648);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((192106, 'spell_sha_instinctive_imbuements'), (378081, 'spell_sha_swiftness_stormstream'), (443454, 'spell_sha_swiftness_stormstream'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(974, 'spell_sha_earth_shield_aura'),
(974, 'spell_sha_earth_shield_elemental_orbit'),
(52127, 'spell_sha_instinctive_imbuements'),
(192106, 'spell_sha_instinctive_imbuements'),
(378081, 'spell_sha_swiftness_stormstream'),
(383648, 'spell_sha_earth_shield_aura'),
(443454, 'spell_sha_swiftness_stormstream');
