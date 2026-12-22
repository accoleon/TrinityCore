-- Preternatural Antivenom 1295775 (healer trinket): the heal proc at the client data's procs per minute, and the ally's buff on damage taken.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_item_preternatural_antivenom','spell_item_preternatural_antivenom_buff');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1295775,'spell_item_preternatural_antivenom'),
(1305846,'spell_item_preternatural_antivenom_buff');
DELETE FROM `spell_proc` WHERE `SpellId` IN (1295775,1305846);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1295775,0,0,0,0,0,0,0,0,2,2,0,0,0,0,100,0,0),
(1305846,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,0,0);
