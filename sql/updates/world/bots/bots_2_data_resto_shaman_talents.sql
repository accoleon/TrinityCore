-- Restoration Shaman talents: Undercurrent 382194 (through Mastery: Deep Healing 77226), Resurgence 16196, Primal Tide Core
-- 382045, Mana Spring 381930, Coalescing Water 470076 (Healing Wave 77472 / Chain Heal 1064), Torrent 200072's critical
-- strike part (Riptide 61295), Totemic Rebound 445025's Chain Heal to a totem, Wind Barrier 445031, Spirit Link 98017.
-- Coalescing Water 470077: the next Riptide its modifier raises consumes every stack (one charge, as Nature's Swiftness
-- 378081's row); an add-percent-modifier aura gets no proc entry by default.
-- Spirit Link Totem 53006 casts its damage reduction area aura 98007 and the health redistribution 98017 on summon.

DELETE FROM `creature_template_spell` WHERE `CreatureID`=53006;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(53006, 0, 98007),
(53006, 1, 98017);

DELETE FROM `spell_proc` WHERE `SpellId`=470077;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Charges`) VALUES
(470077, 11, 7, 1, 8, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (16196, 77226, 98017, 381930, 382045, 445031);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1064, 'spell_sha_chain_heal_totemic_rebound'), (1064, 'spell_sha_coalescing_water'), (61295, 'spell_sha_riptide_torrent'), (77472, 'spell_sha_coalescing_water'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1064, 'spell_sha_chain_heal_totemic_rebound'),
(1064, 'spell_sha_coalescing_water'),
(16196, 'spell_sha_resurgence'),
(61295, 'spell_sha_riptide_torrent'),
(77226, 'spell_sha_mastery_deep_healing'),
(77472, 'spell_sha_coalescing_water'),
(98017, 'spell_sha_spirit_link'),
(381930, 'spell_sha_mana_spring'),
(382045, 'spell_sha_primal_tide_core'),
(445031, 'spell_sha_wind_barrier');
