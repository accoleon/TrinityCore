-- Brewmaster Mastery: Elusive Brawler: 195630 is removed on a dodge (script); 117906 grants stacks from auto attacks taken and Blackout Kick only (script)

DELETE FROM `spell_proc` WHERE `SpellId`=195630;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `HitMask`) VALUES
(195630, 40, 16);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (117906, 195630);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(117906, 'spell_monk_mastery_elusive_brawler'),
(195630, 'spell_monk_elusive_brawler');
