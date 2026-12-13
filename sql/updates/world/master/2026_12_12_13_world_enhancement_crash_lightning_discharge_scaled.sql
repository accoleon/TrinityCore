-- 195592 Crash Lightning (discharge): one discharge per Stormstrike or Lava Lash hit carries the damage of every running
-- weapon enhancement application.
DELETE FROM `spell_script_names` WHERE `spell_id`=195592 AND `ScriptName`='spell_sha_crash_lightning_discharge';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(195592, 'spell_sha_crash_lightning_discharge');
