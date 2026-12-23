-- Thorim's Invocation 384444: during Doom Winds or Ascendance, Stormstrike 17364 and Crash Lightning 187874 consume
-- Maelstrom Weapon to discharge a Lightning Bolt or Chain Lightning.

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_sha_thorims_invocation_doom_winds' AND `spell_id` IN (17364, 187874);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(17364, 'spell_sha_thorims_invocation_doom_winds'),
(187874, 'spell_sha_thorims_invocation_doom_winds');
