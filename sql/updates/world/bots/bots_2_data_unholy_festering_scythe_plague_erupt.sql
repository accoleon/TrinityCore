-- Unholy Death Knight: Festering Strike grants Festering Scythe; Festering Scythe grants its plague Period buff and Lesser Ghoul
-- stacks, and the buff recalculates the running plagues; Scourge Strike, Clawing Shadows and Vampiric Strike erupt the plagues
-- on the target and spread Virulent Plague.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (458128, 1241077);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((55090, 'spell_dk_scourge_strike_plagues'), (85948, 'spell_dk_festering_strike_scythe'), (207311, 'spell_dk_scourge_strike_plagues'), (433895, 'spell_dk_scourge_strike_plagues'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(55090, 'spell_dk_scourge_strike_plagues'),
(85948, 'spell_dk_festering_strike_scythe'),
(207311, 'spell_dk_scourge_strike_plagues'),
(433895, 'spell_dk_scourge_strike_plagues'),
(458128, 'spell_dk_festering_scythe'),
(1241077, 'spell_dk_festering_scythe_haste');
