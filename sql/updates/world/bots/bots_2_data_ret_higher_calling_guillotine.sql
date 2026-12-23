-- Templar Higher Calling 431687 extends Shake the Heavens; Zul'jin's Guillotine Technique 1291728 casts Guillotine 1306604
-- 431687 procs on a successful cast (DB2 ProcTypeMask2 4), triggered casts included: the Crusading Strikes swing and the
-- Divine Toll Hammer of Wrath are triggered

DELETE FROM `spell_proc` WHERE `SpellId`=431687;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(431687, 10, 4, 7, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (431687, 1291728);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431687, 'spell_pal_higher_calling'),
(1291728, 'spell_item_zuljins_guillotine_technique');
