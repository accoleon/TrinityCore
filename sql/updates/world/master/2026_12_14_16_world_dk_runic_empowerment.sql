-- Runic Empowerment 81229 (Frost specialization spell): each Runic Power a cast spends has a 1.8% chance to grant a Rune.
-- The aura has no proc data: it procs on the cast phase of a harmful or helpful spell or ability (Icy Talons 194878's
-- proc flags plus the helpful ones for Breath of Sindragosa); the script rolls the chance from the Runic Power cost.
DELETE FROM `spell_proc` WHERE `SpellId`=81229;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(81229,0,15,0,0,0,0,2446352,4,0,1,0,0,0,0,100,0,0);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dk_runic_empowerment';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(81229,'spell_dk_runic_empowerment');
