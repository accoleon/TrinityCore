-- Absorb Elements (Elemental Focus) drains a fresh corpse into the Elemental Absorb credit it is worth
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_azure_span_absorb_elements','spell_azure_span_elemental_absorb');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(373160,'spell_azure_span_absorb_elements'),
(373166,'spell_azure_span_elemental_absorb'),
(373168,'spell_azure_span_elemental_absorb'),
(373170,'spell_azure_span_elemental_absorb');
