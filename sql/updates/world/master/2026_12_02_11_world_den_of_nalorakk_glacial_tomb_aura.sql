-- Den of Nalorakk: Glacial Tomb 1241464 (the aura on the encased player) casts its linked summon from the script and ends
-- when the player has no living Glacial Tomb 246591 of its own.
DELETE FROM `spell_script_names` WHERE `spell_id`=1241464 AND `ScriptName`='spell_den_of_nalorakk_glacial_tomb_aura';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1241464, 'spell_den_of_nalorakk_glacial_tomb_aura');
