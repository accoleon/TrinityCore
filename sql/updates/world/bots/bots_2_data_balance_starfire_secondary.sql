-- Balance: Starfire 194153 deals effect 2 percent of its damage to the enemies around its target, and Lunar Calling 429523 raises the primary target's damage only.

DELETE FROM `spell_script_names` WHERE `spell_id`=194153 AND `ScriptName`='spell_dru_starfire_secondary';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(194153, 'spell_dru_starfire_secondary');
