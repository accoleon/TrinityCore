-- Arcane Surge 365350 applies its damage buff 365362 and Clearcasting; Touch of the Magi 321507 grants Clearcasting with
-- Aegwynn's Technique 1243507.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (321507, 365350);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(321507, 'spell_mage_touch_of_the_magi_aegwynns_technique'),
(365350, 'spell_mage_arcane_surge');
