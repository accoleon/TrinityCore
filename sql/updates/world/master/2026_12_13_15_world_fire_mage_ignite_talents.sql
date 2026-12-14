-- Fire Mage: Intensifying Flame on the Ignite tick, Fevered Incantation, the Fire Mana Cascade haste buff, Fire's Ire inside
-- Combustion and the Arcane Phoenix that Combustion summons with Invocation: Arcane Phoenix.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_ignite_intensifying_flame','spell_mage_fevered_incantation','spell_mage_fevered_incantation_buff','spell_mage_mana_cascade_fire','spell_mage_combustion_fires_ire','spell_mage_combustion_arcane_phoenix');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(12654,'spell_mage_ignite_intensifying_flame'),
(383810,'spell_mage_fevered_incantation'),
(383811,'spell_mage_fevered_incantation_buff'),
(449314,'spell_mage_mana_cascade_fire'),
(190319,'spell_mage_combustion_fires_ire'),
(190319,'spell_mage_combustion_arcane_phoenix');
