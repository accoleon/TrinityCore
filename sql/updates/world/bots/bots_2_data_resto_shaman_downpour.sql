-- Restoration Shaman: Downpour. The talent 462486 grants the button override 462488, the button 462603 heals with 207778 at the
-- shaman's rains.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (207778, 462486, 462603);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(207778, 'spell_sha_downpour_heal'),
(462486, 'spell_sha_downpour_talent'),
(462603, 'spell_sha_downpour');
