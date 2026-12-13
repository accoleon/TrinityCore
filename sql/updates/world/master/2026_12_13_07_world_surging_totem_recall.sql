-- 1221348 Summon your Surging Totem nearby: moves the standing Surging Totem (spell_sha_surging_totem_recall)
DELETE FROM `spell_script_names` WHERE `spell_id` = 1221348;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1221348, 'spell_sha_surging_totem_recall');
