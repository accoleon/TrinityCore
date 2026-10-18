-- item 662: Light's Deliverance. 433732 (the free-Hammer-of-Light buff, -100% Holy Power cost on 427453) has no SpellAuraOptions in
-- DB2, so nothing consumed it: give it a spell_proc row like 427441/1246643 (family 10, mask0 0x20000000 = Hammer of Light only,
-- cast-successful, 1 charge). The 425518 periodic consumer + the 427453 AfterCast are scripted (spell_paladin.cpp).
DELETE FROM `spell_proc` WHERE `SpellId`=433732;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(433732,0,10,0x20000000,0,0,0,0,0x4,0x7,0x1,0,0,0,0,100,0,1);

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_pal_lights_deliverance';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(425518,'spell_pal_lights_deliverance');
