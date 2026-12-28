-- Sharpened Lightwood Slasher 1296732 (equip): deals Searing Lightwood 1296735 with the damage its own effect holds.

DELETE FROM `spell_script_names` WHERE `spell_id`=1296732;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296732, 'spell_item_sharpened_lightwood_slasher');
