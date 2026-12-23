-- Condensation 1300642, the watery shield of the Restoration Shaman 12.1 class set 4pc, can be a critical one.

DELETE FROM `spell_script_names` WHERE `spell_id`=1300642;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1300642, 'spell_sha_condensation');
