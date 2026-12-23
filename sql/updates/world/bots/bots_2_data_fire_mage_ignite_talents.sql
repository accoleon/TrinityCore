-- Fire Mage: Intensifying Flame on the Ignite tick, Fevered Incantation, the Fire Mana Cascade haste buff, Fire's Ire inside
-- Combustion and the Arcane Phoenix that Combustion summons with Invocation: Arcane Phoenix.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (12654, 383810, 383811, 449314);
DELETE FROM `spell_script_names` WHERE `spell_id`=190319 AND `ScriptName` IN ('spell_mage_combustion_arcane_phoenix', 'spell_mage_combustion_fires_ire');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(12654, 'spell_mage_ignite_intensifying_flame'),
(190319, 'spell_mage_combustion_arcane_phoenix'),
(190319, 'spell_mage_combustion_fires_ire'),
(383810, 'spell_mage_fevered_incantation'),
(383811, 'spell_mage_fevered_incantation_buff'),
(449314, 'spell_mage_mana_cascade_fire');
