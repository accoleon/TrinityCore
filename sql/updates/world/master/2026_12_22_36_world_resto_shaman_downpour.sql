-- Restoration Shaman: Downpour. The talent 462486 grants the button override 462488, the button 462603 heals with 207778 at the
-- shaman's rains.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_downpour', 'spell_sha_downpour_heal', 'spell_sha_downpour_talent');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(462486, 'spell_sha_downpour_talent'),
(462603, 'spell_sha_downpour'),
(207778, 'spell_sha_downpour_heal');
