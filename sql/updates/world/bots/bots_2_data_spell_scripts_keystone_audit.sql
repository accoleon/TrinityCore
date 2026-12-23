-- Blade Flurry copy 22482 strikes only its own target; Blade Flurry's Deft Maneuvers strike 429951; Reap the Storm from
-- Cleave and its shared internal cooldown; Niuzao's Stomp on Blackout Kick at the monk's attack power; Breath of Fire's burn on brewed enemies;
-- Ancestral Awakening
-- Ancestral Awakening 382309: the heal of Healing Wave 77472 (SpellFamilyFlags[2] 0x10000) or Riptide 61295 (0x10)

DELETE FROM `spell_proc` WHERE `SpellId`=382309;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(382309, 11, 65552, 17408, 2, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (22482, 227291, 382309, 382311, 429951, 444775);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((845, 'spell_warr_cleave_reap_the_storm'), (115181, 'spell_monk_breath_of_fire_burn'), (205523, 'spell_monk_blackout_kick_niuzao_stomp'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(845, 'spell_warr_cleave_reap_the_storm'),
(22482, 'spell_rog_blade_flurry_copy'),
(115181, 'spell_monk_breath_of_fire_burn'),
(205523, 'spell_monk_blackout_kick_niuzao_stomp'),
(227291, 'spell_monk_niuzao_stomp'),
(382309, 'spell_sha_ancestral_awakening'),
(382311, 'spell_sha_ancestral_awakening_heal'),
(429951, 'spell_rog_blade_flurry_strike'),
(444775, 'spell_warr_reap_the_storm');
