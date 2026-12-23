-- Protection warrior: Ignore Pain (190456) reduces each hit by half and adds to the absorb left; Violent Outburst (386477)
-- counts the Rage spent into Seeing Red (386486) and grants Violent Outburst (386478) every 250 Rage; the Shield Slam that
-- spends Violent Outburst grants Ignore Pain; Snap Induction (456270) grants Thunder Blast on Demoralizing Shout only.
-- 386477: one proc per cast (cast phase), on the DB2 proc flags.
-- 386478: spent by the cast it modified (PROC_ATTR_REQ_SPELLMOD, cast phase, one charge), like the other next-cast buffs.

DELETE FROM `spell_proc` WHERE `SpellId` IN (386477, 386478);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`, `Charges`) VALUES
(386477, 4, 7, 1, 0, 100, 0),
(386478, 4, 7, 1, 8, 100, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (190456, 386477, 386478, 456270);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(190456, 'spell_warr_ignore_pain'),
(386477, 'spell_warr_violent_outburst'),
(386478, 'spell_warr_violent_outburst_buff'),
(456270, 'spell_warr_snap_induction_proc');
