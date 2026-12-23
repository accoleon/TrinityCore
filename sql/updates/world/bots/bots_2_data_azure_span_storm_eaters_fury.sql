-- The Storm-Eater's Fury (70041): the Arcane Disc defence of Vakthros.
-- Sources (client DB2): the click spell Vehicle Defense (DNT) 382534 credits "Arcane Disc boarded" 193842 and its
-- linked summons are the ridden Arcane Disc 193845 (382535, SummonProperties 5421, ride spell 173426 in the effect's
-- base points) and the Storm Ritual Orb 193933 (382637); its AuraInterruptFlags2 AbandonVehicle ends both with the ride.
-- The disc's bar is OverrideSpellData 2330 (Arcane Blast 394720, Kalecgos's Aid 394760, Leave Vehicle 394722 in slot 6),
-- 2342 (Arcane Blast, Azure Dispel 396373, Leave Vehicle) and 2341 (adds Kalecgos's Aid 396403); the kill credits are
-- Kill Credit (DNT) 394755 (198718, army repelled), 396389 (199369, funnel dispelled), 396398 (199371, army eliminated)
-- and Raszageth Convo (DNT) 394740 (199337, the hidden objective). Dialogue: BroadcastText 229192-229196.
-- Approximated (no retail data in the client files or the reference cores): the disc's Vehicle 7827 (a single
-- controlling seat with a fixed position, the turret vehicles of the same build), the army's creatures (the unspawned
-- Fire Elemental 198688 and Air Elemental 199380 beside the credit entries), the Storm Funnel's creature (the unspawned
-- Hazard Tornado 187367), every position, the dialogue's speakers and the event's timing.
-- The clickable disc beside Archmage Khadgar (the guide's 78.03,32.44).
-- The ridden disc: its vehicle, its script and the first bar (OverrideSpellData 2330).
-- Where the linked summons land: the disc on the boarding spot, the orb above the battlefield.
-- The Primalist army (hostile, passive under the disc) and the Storm Funnels; the KillCredit columns name the
-- objective each counts for.
-- Dialogue (BroadcastText), whispered to the rider only.
-- The rider's Vehicle Defense aura runs the event (the disc's own AI is set aside while the rider charms it).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=193842 AND `SourceEntry`=382534;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 193842, 382534, 0, 0, 47, 0, 70041, 8, 0, '', 'Arcane Disc - Vehicle Defense spellclick only while The Storm-Eater\'s Fury is incomplete');

DELETE FROM `creature` WHERE `guid`=99616280;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99616280, 193842, 2444, -3281.69, -3001.77, 1245.3, 3.6, 30);

UPDATE `creature_template` SET `KillCredit1`=199369, `faction`=35 WHERE `entry`=187367;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=193842;
UPDATE `creature_template` SET `faction`=35, `VehicleId`=7827, `ScriptName`='npc_azure_span_storm_eaters_fury_disc' WHERE `entry`=193845;
UPDATE `creature_template` SET `KillCredit1`=198718, `KillCredit2`=199371, `faction`=14 WHERE `entry` IN (198688, 199380);

DELETE FROM `creature_template_spell` WHERE `CreatureID`=193845;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(193845, 0, 394720),
(193845, 1, 394760),
(193845, 5, 394722);

DELETE FROM `creature_text` WHERE `CreatureID` IN (189938, 193837);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(189938, 0, 0, 'Weakling... you need a mortal to defend you!', 14, 100, 229192, 5, 'Raszageth - The Storm-Eater\'s Fury boarding'),
(189938, 1, 0, 'Abominations, both of you... and you will perish here, cold and alone!', 14, 100, 229193, 5, 'Raszageth - The Storm-Eater\'s Fury army'),
(189938, 2, 0, 'You have failed, "Aspect". You will soon learn that killing you would have been a mercy.', 14, 100, 229195, 5, 'Raszageth - The Storm-Eater\'s Fury last wave'),
(189938, 3, 0, 'Now you can watch your empire collapse alongside your false queen.', 14, 100, 229196, 5, 'Raszageth - The Storm-Eater\'s Fury retreat'),
(193837, 0, 0, 'He is not alone!', 14, 100, 229194, 5, 'Archmage Khadgar - The Storm-Eater\'s Fury boarding');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=193842;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(193842, 382534, 3);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (382534, 394720, 394722, 394760, 396373, 396403);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(382534, 'spell_azure_span_vehicle_defense'),
(394720, 'spell_azure_span_disc_arcane_blast'),
(394722, 'spell_azure_span_disc_leave_vehicle'),
(394760, 'spell_azure_span_disc_kalecgos_aid'),
(396373, 'spell_azure_span_disc_azure_dispel'),
(396403, 'spell_azure_span_disc_kalecgos_aid');

DELETE FROM `spell_target_position` WHERE `ID` IN (382535, 382637);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(382535, 0, 0, 2444, -3281.69, -3001.77, 1246.3, 3.6),
(382637, 0, 0, 2444, -3350, -3022, 1278, 0);
