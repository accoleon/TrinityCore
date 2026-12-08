-- The Venomous Abyss (map 3004), The Tomb of Ula'tek: the spells of The Coiled Altar and Ula'tek that need a script.
-- 1288624 Dreadful Presence: its periodic trigger names no spell; the script casts the raid damage 1288635 each tick.
-- 1286835 Necrotic Vapors: the raid damage counts once per stack of Ula'tek's aura 1286834.
-- 1287265 Spectral Coils: the crash's damage falls with each player within 10 yd of the Spectral Coil.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1288624, 1286835, 1287265);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1288624, 'spell_malacrass_dreadful_presence'),
(1286835, 'spell_ulatek_necrotic_vapors'),
(1287265, 'spell_gore_rattle_spectral_coil_impact');

-- The Coalesced Venom globules of Toxic Deluge and the fragments of Malacrass that Soulbinding tears from Zul'jan run on
-- the encounter's timed-add AI.
UPDATE `creature_template` SET `ScriptName`='npc_venomous_abyss_timed_add' WHERE `entry` IN (264005, 261763);

-- The melee of Ula'tek and Zul'jan: Warcraft Logs Raid Finder kills show about 140000 per hit on the tank; at a damage
-- modifier of 1 these two hit for about 2000.
UPDATE `creature_template_difficulty` SET `DamageModifier`=65 WHERE `Entry` IN (268956, 257911) AND `DifficultyID`=0;
