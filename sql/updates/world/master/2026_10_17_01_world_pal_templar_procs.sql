-- item 635: Templar procs. DB2 gives 432929/427445/427441/1246643 ProcTypeMask2=4 (cast successful) with no class mask,
-- so every cast re-procs Divine Hammer (198034) and Light's Guidance, and any cast eats the Hammer of Light charge.
-- SpellFamilyMask2 0x10000000 is set only by Divine Toll 375576 (+ its old 304971 and Divine Resonance auras) among
-- SpellClassSet=10; 0x00000010 adds Wake of Ashes 255937 for the Retribution side (spell_pal_lights_guidance narrows by spec).
-- SpellFamilyMask0 0x20000000 is set only by Hammer of Light 427453: the ready buffs drop their charge on that cast only.
-- ProcFlags/Chance/Charges 0 = DB2 defaults (ProcTypeMask2=4, 101%, 1 charge on the buffs). SpellPhaseMask 1 = cast.
DELETE FROM `spell_proc` WHERE `SpellId` IN (432929,427445,427441,1246643);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(432929, 0,10,0x00000000,0,0x10000000,0,0,0,0x7,0x1,0,0,0,0,0,0,0), -- Divine Hammer: Divine Toll only
(427445, 0,10,0x00000000,0,0x10000010,0,0,0,0x7,0x1,0,0,0,0,0,0,0), -- Light's Guidance: Divine Toll (Prot) / Wake of Ashes (Ret)
(427441, 0,10,0x20000000,0,0x00000000,0,0,0,0x7,0x1,0,0,0,0,0,0,0), -- Hammer of Light (Ret ready): consumed by 427453
(1246643,0,10,0x20000000,0,0x00000000,0,0,0,0x7,0x1,0,0,0,0,0,0,0); -- Hammer of Light (Prot ready): consumed by 427453

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_lights_guidance','spell_pal_hammer_of_light');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(427445,'spell_pal_lights_guidance'),
(427453,'spell_pal_hammer_of_light');
