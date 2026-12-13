-- Fire Mage: the Hot Streak! marker (Pyroclasm roll and empowered cast) on the Flamestrike 1254851 the Fire spec knows,
-- and From the Ashes 342344 (direct damage spells shorten the Fire Blast recharge).
DELETE FROM `spell_script_names` WHERE `spell_id` = 1254851 AND `ScriptName` = 'spell_mage_hot_streak_ignite_marker';
DELETE FROM `spell_script_names` WHERE `spell_id` = 342344 AND `ScriptName` = 'spell_mage_from_the_ashes';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1254851, 'spell_mage_hot_streak_ignite_marker'),
(342344, 'spell_mage_from_the_ashes');
