-- Outlaw Rogue and Trickster scripts: Unseen Blade triggers (Sinister Strike, Ambush, Pistol Shot with Clever Combatant),
-- Coup de Grace and its three damage strikes, Killing Spree and its strike, Blade Rush, Blade Flurry's cast and initial
-- strike, Adrenaline Rush, Supercharger, Preparation, Thistle Tea, Danger Sense. Grand Melee 193358, Deepening Shadows
-- 185314, Kingsbane 385627 and the Sinister Strike set bonus script lost the effects their hooks bound to.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (8676, 13750, 57841, 57842, 271877, 271881, 331850, 381623, 441146, 441776, 462140, 462239, 462240, 470347, 1267220, 1277933);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((13877, 'spell_rog_blade_flurry_cast'), (185314, 'spell_rog_deepening_shadows'), (185763, 'spell_rog_unseen_blade_trigger'), (193315, 'spell_rog_sinister_strike'), (193315, 'spell_rog_unseen_blade_trigger'), (193358, 'spell_rog_grand_melee'), (385627, 'spell_rog_kingsbane'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8676, 'spell_rog_strike_ends_stealth'),
(8676, 'spell_rog_unseen_blade_trigger'),
(8676, 'spell_rog_unshakeable_drive'),
(13750, 'spell_rog_adrenaline_rush'),
(13877, 'spell_rog_blade_flurry_cast'),
(57841, 'spell_rog_killing_spree_strike'),
(57842, 'spell_rog_killing_spree_strike'),
(185763, 'spell_rog_unseen_blade_trigger'),
(193315, 'spell_rog_unseen_blade_trigger'),
(271877, 'spell_rog_blade_rush'),
(271881, 'spell_rog_blade_rush_damage'),
(331850, 'spell_rog_blade_flurry_strike'),
(381623, 'spell_rog_thistle_tea'),
(441146, 'spell_rog_unseen_blade'),
(441776, 'spell_rog_coup_de_grace'),
(462140, 'spell_rog_coup_de_grace_damage'),
(462239, 'spell_rog_coup_de_grace_damage'),
(462240, 'spell_rog_coup_de_grace_damage'),
(470347, 'spell_rog_supercharger'),
(1267220, 'spell_rog_danger_sense'),
(1277933, 'spell_rog_preparation');
