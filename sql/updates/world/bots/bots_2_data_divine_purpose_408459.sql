-- Retribution Divine Purpose 408459 (free-spender buff 408458): same script and proc rows as 223817 / 223819

DELETE FROM `spell_proc` WHERE `SpellId` IN (408458, 408459);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellPhaseMask`, `AttributesMask`) VALUES
(408458, 10, 1, 8),
(408459, 10, 1, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (223819, 408458, 408459);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(223819, 'spell_pal_divine_purpose_buff'),
(408458, 'spell_pal_divine_purpose_buff'),
(408459, 'spell_pal_divine_purpose');
