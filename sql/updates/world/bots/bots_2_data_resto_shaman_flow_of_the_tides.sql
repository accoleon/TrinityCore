-- Restoration Shaman: Flow of the Tides 382039 (Chain Heal on a target carrying the shaman's Riptide consumes it and heals for more).

DELETE FROM `spell_script_names` WHERE `spell_id`=1064 AND `ScriptName`='spell_sha_chain_heal_flow_of_the_tides';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1064, 'spell_sha_chain_heal_flow_of_the_tides');
