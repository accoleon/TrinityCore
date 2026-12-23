-- Demonology Implosion and To Hell and Back; Frost Comet Storm talent; Balance Starfall overlap
-- Implosion 196277 and its explosion 196278, Isolated Implosion 1306077 (Warlock Demonology 12.1 Class Set 4pc), and the
-- To Hell and Back Wild Imp 143622, which fights as the Hand of Gul'dan Wild Imp 55659 does
-- Comet Storm 1247777 (Frost talent): only a cast of Ray of Frost grants Comet Storm! 1247778
-- Starfall 191034: overlapping casts are stacks with their own duration; Starfall 191037 deals its damage once per stack

UPDATE `creature_template` SET `ScriptName`='npc_warl_wild_imp' WHERE `entry`=143622;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (191037, 196277, 196278, 1247777, 1306077);
DELETE FROM `spell_script_names` WHERE `spell_id`=191034 AND `ScriptName`='spell_dru_starfall_overlap';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(191034, 'spell_dru_starfall_overlap'),
(191037, 'spell_dru_starfall_overlap_damage'),
(196277, 'spell_warl_implosion'),
(196278, 'spell_warl_implosion_damage'),
(1247777, 'spell_mage_comet_storm_talent'),
(1306077, 'spell_warl_isolated_implosion');
