-- Light's Deliverance. 433732 (the free-Hammer-of-Light buff, -100% Holy Power cost on 427453) has no SpellAuraOptions in
-- DB2, so nothing consumed it: give it a spell_proc row like 427441/1246643 (family 10, mask0 0x20000000 = Hammer of Light only,
-- cast-successful, 1 charge). The 425518 periodic consumer + the 427453 AfterCast are scripted (spell_paladin.cpp).

DELETE FROM `spell_proc` WHERE `SpellId`=433732;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`, `Charges`) VALUES
(433732, 10, 536870912, 4, 7, 1, 100, 1);

DELETE FROM `spell_script_names` WHERE `spell_id`=425518;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(425518, 'spell_pal_lights_deliverance');
