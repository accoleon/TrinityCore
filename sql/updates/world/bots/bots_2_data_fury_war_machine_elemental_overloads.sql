-- War Machine 262231: only the warrior's own specialization's auto attack Rage effect applies.
-- Bladestorm 446035 / 227847: each Imminent Demise 445606 stack adds one strike.
-- Recklessness 1719: Rampaging Berserker 1269309's Rampage cost and damage during Recklessness.
-- Power of the Maelstrom 191861 (Lightning Bolt / Chain Lightning, once per cast) grants 191877; Lava Burst spends one
-- 191877 stack, and with Fusion of Elements the spent stack fires an Elemental Blast.
-- Xuen's Battlegear 392993: a critical Rising Sun Kick 185099 and each Spinning Crane Kick channel (101546 / 107270) cut
-- Fists of Fury's cooldown.
-- Mastery: Elemental Overload 168534 also procs from a triggered Elemental Blast (Fusion of Elements); the script keeps
-- its five base spells, so Overloads still do not chain.

DELETE FROM `spell_proc` WHERE `SpellId` IN (191861, 191877);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(191861, 11, 3, 65536, 7, 1, 0, 100),
(191877, 11, 0, 65536, 7, 1, 24, 100);
UPDATE `spell_proc` SET `AttributesMask`=1 WHERE `SpellId`=168534;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1719, 191861, 191877, 262231);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((101546, 'spell_monk_xuens_battlegear_spinning_crane_kick'), (107270, 'spell_monk_xuens_battlegear_spinning_crane_kick_damage'), (185099, 'spell_monk_xuens_battlegear_rising_sun_kick'), (227847, 'spell_warr_bladestorm_imminent_demise'), (446035, 'spell_warr_bladestorm_imminent_demise'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1719, 'spell_warr_recklessness_rampaging_berserker'),
(101546, 'spell_monk_xuens_battlegear_spinning_crane_kick'),
(107270, 'spell_monk_xuens_battlegear_spinning_crane_kick_damage'),
(185099, 'spell_monk_xuens_battlegear_rising_sun_kick'),
(191861, 'spell_sha_power_of_the_maelstrom'),
(191877, 'spell_sha_power_of_the_maelstrom_consumed'),
(227847, 'spell_warr_bladestorm_imminent_demise'),
(262231, 'spell_warr_war_machine_rage'),
(446035, 'spell_warr_bladestorm_imminent_demise');
