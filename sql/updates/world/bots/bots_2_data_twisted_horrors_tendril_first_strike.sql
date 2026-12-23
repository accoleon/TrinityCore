-- Twisted Horror's Tendril: the first strike against a new target grants three Devastating Power applications

DELETE FROM `spell_script_names` WHERE `spell_id`=1310446;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1310446, 'spell_item_twisted_horrors_tendril_first_strike');
