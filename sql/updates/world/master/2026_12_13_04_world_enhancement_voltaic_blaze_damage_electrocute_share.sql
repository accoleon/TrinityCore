-- Enhancement: Voltaic Blaze's Nature damage 1259101 (always a critical strike), Storm Unleashed's electrocute 1252431
-- (the share of the Crash Lightning hit it was cast with).
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
    (1259101, 'spell_sha_voltaic_blaze_nature_damage'),
    (1252431, 'spell_sha_crash_lightning_unleashed'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1259101, 'spell_sha_voltaic_blaze_nature_damage'),
(1252431, 'spell_sha_crash_lightning_unleashed');
