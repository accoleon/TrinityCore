-- Nek'zali the Soulcoiler: Anguished Echo (1295586) lands Anguished Echoes (1294846), which logs the players it strikes.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1294846, 1295586);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1294846, 'spell_nekzali_anguished_echoes'),
(1295586, 'spell_nekzali_anguished_echo');
