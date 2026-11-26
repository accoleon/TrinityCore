-- Retribution Divine Purpose 408459 (free-spender buff 408458): same script and proc rows as 223817 / 223819
DELETE FROM `spell_script_names` WHERE `spell_id`=408459 AND `ScriptName`='spell_pal_divine_purpose';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (408459,'spell_pal_divine_purpose');

DELETE FROM `spell_proc` WHERE `SpellId` IN (408459,408458);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(408459,0,10,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0),
(408458,0,10,0,0,0,0,0,0,0,1,0,8,0,0,0,0,0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (408458,223819) AND `ScriptName`='spell_pal_divine_purpose_buff';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (408458,'spell_pal_divine_purpose_buff'),(223819,'spell_pal_divine_purpose_buff');
