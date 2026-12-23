-- Purging Flames (1259471): its buff 1259491 comes from a Voltaic Blaze cast only, and the next Lava Burst spends it.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1259471, 1259491);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1259471, 'spell_sha_purging_flames'),
(1259491, 'spell_sha_purging_flames_buff');
