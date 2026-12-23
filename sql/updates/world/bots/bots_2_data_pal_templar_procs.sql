-- Templar procs. DB2 gives 432929/427445/427441/1246643 ProcTypeMask2=4 (cast successful) with no class mask,
-- so every cast re-procs Divine Hammer (198034) and Light's Guidance, and any cast eats the Hammer of Light charge.
-- SpellFamilyMask2 0x10000000 is set only by Divine Toll 375576 (+ its old 304971 and Divine Resonance auras) among
-- SpellClassSet=10; 0x00000010 adds Wake of Ashes 255937 for the Retribution side (spell_pal_lights_guidance narrows by spec).
-- SpellFamilyMask0 0x20000000 is set only by Hammer of Light 427453: the ready buffs drop their charge on that cast only.
-- ProcFlags/Chance/Charges 0 = DB2 defaults (ProcTypeMask2=4, 101%, 1 charge on the buffs). SpellPhaseMask 1 = cast.
-- Divine Hammer: Divine Toll only
-- Light's Guidance: Divine Toll (Prot) / Wake of Ashes (Ret)
-- Hammer of Light (Ret ready): consumed by 427453
-- Hammer of Light (Prot ready): consumed by 427453

DELETE FROM `spell_proc` WHERE `SpellId` IN (427441, 427445, 432929, 1246643);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask2`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(427441, 10, 536870912, 0, 7, 1),
(427445, 10, 0, 268435472, 7, 1),
(432929, 10, 0, 268435456, 7, 1),
(1246643, 10, 536870912, 0, 7, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (427445, 427453);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(427445, 'spell_pal_lights_guidance'),
(427453, 'spell_pal_hammer_of_light');
