-- Infusion of Light 54149 (item 1118): consumed by Flash of Light 19750 (SpellFamilyFlags bit 30), Judgment 275773 (bit 19,
-- set only by the Judgment spells) and Hammer of Wrath 1241413 (bit 39, set only by the Hammer of Wrath spells); no longer by
-- Holy Light 82326 (SpellFamilyMask2 0x400). spell_pal_infusion_of_light narrows the Judgment / Hammer of Wrath consumers to
-- the Holy spell ids. Phase stays the cast (2).
DELETE FROM `spell_proc` WHERE `SpellId`=54149;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(54149,0x00,10,0x40080000,0x00000080,0x00000000,0x00000000,0x0,0x0,0x0,0x2,0x0,0x0,0,0,0,0,0);

-- Divine Revelations 387808: its refund 387812 is cast by spell_pal_infusion_of_light on a Judgment / Hammer of Wrath that
-- consumes Infusion of Light; the aura itself never procs (its SPELL_AURA_DUMMY effect 0 would cast 387812 on every spell).
DELETE FROM `spell_script_names` WHERE `spell_id`=387808 AND `ScriptName`='spell_pal_divine_revelations';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(387808,'spell_pal_divine_revelations');
