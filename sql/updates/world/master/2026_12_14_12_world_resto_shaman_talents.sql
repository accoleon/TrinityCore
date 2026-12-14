-- Restoration Shaman talents: Undercurrent 382194 (through Mastery: Deep Healing 77226), Resurgence 16196, Primal Tide Core
-- 382045, Mana Spring 381930, Coalescing Water 470076 (Healing Wave 77472 / Chain Heal 1064), Torrent 200072's critical
-- strike part (Riptide 61295), Totemic Rebound 445025's Chain Heal to a totem, Wind Barrier 445031, Spirit Link 98017.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_mastery_deep_healing', 'spell_sha_resurgence', 'spell_sha_primal_tide_core',
    'spell_sha_mana_spring', 'spell_sha_coalescing_water', 'spell_sha_riptide_torrent', 'spell_sha_chain_heal_totemic_rebound',
    'spell_sha_wind_barrier', 'spell_sha_spirit_link');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77226, 'spell_sha_mastery_deep_healing'),
(16196, 'spell_sha_resurgence'),
(382045, 'spell_sha_primal_tide_core'),
(381930, 'spell_sha_mana_spring'),
(77472, 'spell_sha_coalescing_water'),
(1064, 'spell_sha_coalescing_water'),
(61295, 'spell_sha_riptide_torrent'),
(1064, 'spell_sha_chain_heal_totemic_rebound'),
(445031, 'spell_sha_wind_barrier'),
(98017, 'spell_sha_spirit_link');
-- Coalescing Water 470077: the next Riptide its modifier raises consumes every stack (one charge, as Nature's Swiftness
-- 378081's row); an add-percent-modifier aura gets no proc entry by default.
DELETE FROM `spell_proc` WHERE `SpellId` = 470077;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(470077, 0, 11, 0, 0, 0, 0, 0, 0, 7, 1, 0, 8, 0, 0, 0, 0, 1);
-- Spirit Link Totem 53006 casts its damage reduction area aura 98007 and the health redistribution 98017 on summon.
DELETE FROM `creature_template_spell` WHERE `CreatureID` = 53006;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(53006, 0, 98007, 0),
(53006, 1, 98017, 0);
