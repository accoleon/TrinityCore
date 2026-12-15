-- Demonology Implosion and To Hell and Back; Frost Comet Storm talent; Balance Starfall overlap
-- Implosion 196277 and its explosion 196278, Isolated Implosion 1306077 (Warlock Demonology 12.1 Class Set 4pc), and the
-- To Hell and Back Wild Imp 143622, which fights as the Hand of Gul'dan Wild Imp 55659 does
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_implosion', 'spell_warl_implosion_damage', 'spell_warl_isolated_implosion');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(196277, 'spell_warl_implosion'),
(196278, 'spell_warl_implosion_damage'),
(1306077, 'spell_warl_isolated_implosion');

UPDATE `creature_template` SET `ScriptName` = 'npc_warl_wild_imp', `AIName` = '' WHERE `entry` = 143622;

-- Comet Storm 1247777 (Frost talent): only a cast of Ray of Frost grants Comet Storm! 1247778
DELETE FROM `spell_script_names` WHERE `spell_id` = 1247777 AND `ScriptName` = 'spell_mage_comet_storm_talent';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1247777, 'spell_mage_comet_storm_talent');

-- Starfall 191034: overlapping casts are stacks with their own duration; Starfall 191037 deals its damage once per stack
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_starfall_overlap', 'spell_dru_starfall_overlap_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(191034, 'spell_dru_starfall_overlap'),
(191037, 'spell_dru_starfall_overlap_damage');
