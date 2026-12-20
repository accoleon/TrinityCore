-- Outlaw Rogue and Trickster scripts: Unseen Blade triggers (Sinister Strike, Ambush, Pistol Shot with Clever Combatant),
-- Coup de Grace and its three damage strikes, Killing Spree and its strike, Blade Rush, Blade Flurry's cast and initial
-- strike, Adrenaline Rush, Supercharger, Preparation, Thistle Tea, Danger Sense. Grand Melee 193358, Deepening Shadows
-- 185314, Kingsbane 385627 and the Sinister Strike set bonus script lost the effects their hooks bound to.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_rog_unseen_blade_trigger','spell_rog_coup_de_grace','spell_rog_coup_de_grace_damage',
    'spell_rog_trickster_killing_spree','spell_rog_killing_spree','spell_rog_killing_spree_strike','spell_rog_unseen_blade','spell_rog_supercharger',
    'spell_rog_blade_rush','spell_rog_blade_rush_damage','spell_rog_blade_flurry_cast','spell_rog_blade_flurry_strike','spell_rog_adrenaline_rush',
    'spell_rog_preparation','spell_rog_thistle_tea','spell_rog_danger_sense','spell_rog_grand_melee','spell_rog_deepening_shadows','spell_rog_kingsbane',
    'spell_rog_sinister_strike');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(193315,'spell_rog_unseen_blade_trigger'),
(8676,'spell_rog_unseen_blade_trigger'),
(185763,'spell_rog_unseen_blade_trigger'),
(441776,'spell_rog_coup_de_grace'),
(462140,'spell_rog_coup_de_grace_damage'),
(462239,'spell_rog_coup_de_grace_damage'),
(462240,'spell_rog_coup_de_grace_damage'),
(51690,'spell_rog_killing_spree'),
(57841,'spell_rog_killing_spree_strike'),
(57842,'spell_rog_killing_spree_strike'),
(441146,'spell_rog_unseen_blade'),
(470347,'spell_rog_supercharger'),
(271877,'spell_rog_blade_rush'),
(271881,'spell_rog_blade_rush_damage'),
(13877,'spell_rog_blade_flurry_cast'),
(331850,'spell_rog_blade_flurry_strike'),
(13750,'spell_rog_adrenaline_rush'),
(1277933,'spell_rog_preparation'),
(381623,'spell_rog_thistle_tea'),
(1267220,'spell_rog_danger_sense');
