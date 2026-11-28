-- Empyrean Legacy 387170 (Retribution talent): the Avenging Wrath cast grants the buff 387178, whose consumption by Templar's Verdict /
-- Final Verdict / Justicar's Vengeance casts an empowered Divine Storm. Scripts in spell_paladin.cpp.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (387170,387178);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(387170,'spell_pal_empyrean_legacy'),
(387178,'spell_pal_empyrean_legacy_buff');

-- DB2: ProcTypeMask2 CAST_SUCCESSFUL (ProcFlags2 0x4), CAST phase (1); AttributesMask 2 = PROC_ATTR_TRIGGERED_CAN_PROC (Radiant Glory's
-- Avenging Wrath 454351 is cast triggered from Wake of Ashes); the script keeps the Avenging Wrath ids and gates on the 387441 marker
DELETE FROM `spell_proc` WHERE `SpellId`=387170;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(387170,0,0,0,0,0,0,0,4,0,1,0,2,0,0,100,0,0);
