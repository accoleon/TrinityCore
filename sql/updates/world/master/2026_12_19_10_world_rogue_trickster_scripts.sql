-- Rogue Trickster hero talents: Unseen Blade triggers (Sinister Strike, Ambush, Pistol Shot with Clever Combatant),
-- Coup de Grace and its three damage strikes, Killing Spree's Flawless Form / Disorienting Strikes.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_rog_unseen_blade_trigger','spell_rog_coup_de_grace','spell_rog_coup_de_grace_damage','spell_rog_trickster_killing_spree');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(193315,'spell_rog_unseen_blade_trigger'),
(8676,'spell_rog_unseen_blade_trigger'),
(185763,'spell_rog_unseen_blade_trigger'),
(441776,'spell_rog_coup_de_grace'),
(462140,'spell_rog_coup_de_grace_damage'),
(462239,'spell_rog_coup_de_grace_damage'),
(462240,'spell_rog_coup_de_grace_damage'),
(51690,'spell_rog_trickster_killing_spree');
