-- Blade Flurry copy 22482 strikes only its own target; Blade Flurry's Deft Maneuvers strike 429951; Reap the Storm from
-- Cleave and its shared internal cooldown; Niuzao's Stomp on Blackout Kick at the monk's attack power; Breath of Fire's burn on brewed enemies;
-- Ancestral Awakening (item 1903)
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_rog_blade_flurry_copy', 'spell_warr_cleave_reap_the_storm',
    'spell_warr_reap_the_storm', 'spell_monk_blackout_kick_niuzao_stomp', 'spell_monk_niuzao_stomp', 'spell_monk_breath_of_fire_burn',
    'spell_sha_ancestral_awakening', 'spell_sha_ancestral_awakening_heal');
DELETE FROM `spell_script_names` WHERE `spell_id` = 429951 AND `ScriptName` = 'spell_rog_blade_flurry_strike';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(22482, 'spell_rog_blade_flurry_copy'),
(429951, 'spell_rog_blade_flurry_strike'),
(845, 'spell_warr_cleave_reap_the_storm'),
(444775, 'spell_warr_reap_the_storm'),
(205523, 'spell_monk_blackout_kick_niuzao_stomp'),
(227291, 'spell_monk_niuzao_stomp'),
(115181, 'spell_monk_breath_of_fire_burn'),
(382309, 'spell_sha_ancestral_awakening'),
(382311, 'spell_sha_ancestral_awakening_heal');

-- Ancestral Awakening 382309: the heal of Healing Wave 77472 (SpellFamilyFlags[2] 0x10000) or Riptide 61295 (0x10)
DELETE FROM `spell_proc` WHERE `SpellId` = 382309;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(382309, 0, 11, 0x0, 0x0, 0x10010, 0x0, 0x4400, 0x0, 0x2, 0x2, 0x0, 0x0, 0x0, 0, 100, 0, 0);
