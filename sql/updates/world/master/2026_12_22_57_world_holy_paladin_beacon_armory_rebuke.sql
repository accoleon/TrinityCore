-- Holy Paladin: the beacons of Faith and the Savior follow the same talents as Beacon of Light, Saved by the Light shields their bearers, Armory of
-- Light blocks spells, Authoritative Rebuke shortens Cleanse and Rebuke.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_saved_by_the_light','spell_pal_saved_by_the_light_absorb','spell_pal_armory_of_light','spell_pal_authoritative_rebuke')
    OR (`ScriptName`='spell_pal_holy_beacon_talents' AND `spell_id` IN (156910,1244893));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(156910,'spell_pal_holy_beacon_talents'),
(1244893,'spell_pal_holy_beacon_talents'),
(53563,'spell_pal_saved_by_the_light'),
(156910,'spell_pal_saved_by_the_light'),
(1244893,'spell_pal_saved_by_the_light'),
(157128,'spell_pal_saved_by_the_light_absorb'),
(1277443,'spell_pal_armory_of_light'),
(469886,'spell_pal_authoritative_rebuke');

-- The beacons on damage taken, a second apart (the client data's flags and recovery); the talent on an interrupt or a dispel (hit mask 20480), helpful spells included for Cleanse.
DELETE FROM `spell_proc` WHERE `SpellId` IN (53563,156910,1244893,469886);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(53563,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,1000,0),
(156910,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,1000,0),
(1244893,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,1000,0),
(469886,0,10,0,0,0,0,87312,0,7,2,20480,0,0,0,100,0,0);
