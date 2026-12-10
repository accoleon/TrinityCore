-- War Machine 262231: only the warrior's own specialization's auto attack Rage effect applies.
-- Bladestorm 446035 / 227847: each Imminent Demise 445606 stack adds one strike.
-- Recklessness 1719: Rampaging Berserker 1269309's Rampage cost and damage during Recklessness.
-- Power of the Maelstrom 191861 (Lightning Bolt / Chain Lightning, once per cast) grants 191877; Lava Burst spends one
-- 191877 stack, and with Fusion of Elements the spent stack fires an Elemental Blast.
-- Xuen's Battlegear 392993: a critical Rising Sun Kick 185099 and each Spinning Crane Kick channel (101546 / 107270) cut
-- Fists of Fury's cooldown.
-- Mastery: Elemental Overload 168534 also procs from a triggered Elemental Blast (Fusion of Elements); the script keeps
-- its five base spells, so Overloads still do not chain.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_war_machine_rage','spell_warr_recklessness_rampaging_berserker','spell_warr_bladestorm_imminent_demise','spell_sha_power_of_the_maelstrom','spell_sha_power_of_the_maelstrom_consumed',
    'spell_monk_xuens_battlegear_rising_sun_kick','spell_monk_xuens_battlegear_spinning_crane_kick','spell_monk_xuens_battlegear_spinning_crane_kick_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(262231,'spell_warr_war_machine_rage'),
(1719,'spell_warr_recklessness_rampaging_berserker'),
(446035,'spell_warr_bladestorm_imminent_demise'),
(227847,'spell_warr_bladestorm_imminent_demise'),
(191861,'spell_sha_power_of_the_maelstrom'),
(191877,'spell_sha_power_of_the_maelstrom_consumed'),
(185099,'spell_monk_xuens_battlegear_rising_sun_kick'),
(101546,'spell_monk_xuens_battlegear_spinning_crane_kick'),
(107270,'spell_monk_xuens_battlegear_spinning_crane_kick_damage');

DELETE FROM `spell_proc` WHERE `SpellId` IN (191861,191877);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(191861,0,11,0x3,0,0,0,0x10000,0,0x7,0x1,0,0,0,0,100,0,0),
(191877,0,11,0,0,0,0,0x10000,0,0x7,0x1,0,0x18,0,0,100,0,0);

UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 0x1 WHERE `SpellId` = 168534;
