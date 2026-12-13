-- Reaper's Mark (434765, on the marked enemy): every Shadow or Frost hit of its Death Knight adds stacks (DB2 text), and
-- most of a Frost Death Knight's hits are triggered spells (Obliterate 325461/1264084, Frost Strike 325464, Remorseless
-- Winter 196771, Exterminate 441424/441426, Glacial Advance 195975); without PROC_ATTR_TRIGGERED_CAN_PROC (0x2) they add
-- none and the mark expires at 12 s instead of reaching 40 stacks. ProcFlags and Chance 0 take the DB2 values.
DELETE FROM `spell_proc` WHERE `SpellId` = 434765;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(434765,0,0,0,0,0,0,0,0,1,2,0,2,0,0,0,0,0);
