-- Resurrecting 160029, which Raise Ally, Rebirth and Soulstone put on the player they raise and which bars every other resurrection: its script takes it
-- off once the player lives or no resurrection waits for an answer.

DELETE FROM `spell_script_names` WHERE `spell_id`=160029;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(160029, 'spell_gen_resurrecting');
