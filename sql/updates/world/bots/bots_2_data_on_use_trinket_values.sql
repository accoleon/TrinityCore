-- On-use trinkets whose base points are 0 take their item-level scaled values from the trinket's equip aura:
-- Seed of the Devouring Wild, Font of Venomous Rage, Voracious Heart of Ula'tek, Tattered Amani War Banner,
-- Soulcoiler Ritual Vessel, Latent Purifier and Unstable Felheart Crystal's shield; Vile Vial of Volatile Venom's Empowering Venom and Debilitating
-- Venom change one random secondary stat.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1250580, 1255200, 1291894, 1293316, 1293326, 1295123, 1297761, 1297908, 1307767);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1250580, 'spell_item_seed_of_the_devouring_wild'),
(1255200, 'spell_item_unstable_felheart_crystal'),
(1291894, 'spell_item_soulcoiler_ritual_vessel'),
(1293316, 'spell_item_vile_vial_venom'),
(1293326, 'spell_item_tattered_amani_war_banner'),
(1295123, 'spell_item_vile_vial_venom'),
(1297761, 'spell_item_voracious_heart_of_ulatek'),
(1297908, 'spell_item_font_of_venomous_rage'),
(1307767, 'spell_item_latent_purifier_heal');
