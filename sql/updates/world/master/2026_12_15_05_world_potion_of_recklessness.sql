-- Potion of Recklessness 1236994: the highest secondary stat gains, the lowest loses (spell_item_potion_of_recklessness)
DELETE FROM `spell_script_names` WHERE `spell_id`=1236994 AND `ScriptName`='spell_item_potion_of_recklessness';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1236994,'spell_item_potion_of_recklessness');
