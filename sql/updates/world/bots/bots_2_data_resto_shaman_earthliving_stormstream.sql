-- Restoration Shaman: Earthliving Weapon (imbue, enchant proc, Whirling Earth on Chain Heal) and Stormstream Totem
-- (Riptide and Nature's Swiftness grants, the cast's Stormswell heals, the totem's periodic heal).
-- The Stormstream Totem (256196) casts its periodic heal aura 1267765 (every 2 s: 1267745), as Healing Stream Totem 3527 casts 5672.

DELETE FROM `creature_template_spell` WHERE `CreatureID`=256196;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(256196, 0, 1267765);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (382021, 382022, 1267016, 1267745);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1064, 'spell_sha_chain_heal_whirling_earth'), (1267068, 'spell_sha_stormstream_totem'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1064, 'spell_sha_chain_heal_whirling_earth'),
(382021, 'spell_sha_earthliving_weapon'),
(382022, 'spell_sha_earthliving_weapon_proc'),
(1267016, 'spell_sha_stormstream_totem_talent'),
(1267068, 'spell_sha_stormstream_totem'),
(1267745, 'spell_sha_stormstream_totem_heal');
