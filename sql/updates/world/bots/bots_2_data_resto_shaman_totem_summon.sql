-- Restoration Shaman totem summons: Swelling Tides 1312843 (Healing Stream and Stormstream Totem extend the shaman's
-- Riptides) and Lively Totems 445034 (Healing Stream, Stormstream, Healing Tide and Spirit Link Totem cast a free Chain Heal).

DELETE FROM `spell_script_names` WHERE `spell_id`=98008;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_restoration_totem_summon' AND `spell_id` IN (5394, 108280, 1267068);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(5394, 'spell_sha_restoration_totem_summon'),
(98008, 'spell_sha_restoration_totem_summon'),
(108280, 'spell_sha_restoration_totem_summon'),
(1267068, 'spell_sha_restoration_totem_summon');
