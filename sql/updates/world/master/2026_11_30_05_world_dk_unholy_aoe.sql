-- Unholy Death Knight: Epidemic 207317 / Graveyard 383269 (plagued targets take 212739 / 383313), their damage spells (no splash on the infected target),
-- Necrotic Coil 1242174 (Shadowstrike 1242172 / Shadow 1242178 in a band; the area triggers have no create-properties rows).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_epidemic_graveyard','spell_dk_epidemic_graveyard_damage','spell_dk_necrotic_coil');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(207317,'spell_dk_epidemic_graveyard'),
(383269,'spell_dk_epidemic_graveyard'),
(212739,'spell_dk_epidemic_graveyard_damage'),
(383313,'spell_dk_epidemic_graveyard_damage'),
(1242174,'spell_dk_necrotic_coil');
