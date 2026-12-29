-- The Temporal Conflux campaign of Thaldraszus and its time versions on map 2512 (Primalist Future, Azmerloth, the race and the Black Empire).
-- Catching Up to Chromie (65935): coming to Chromie credits the meeting.
-- Cracks in Time (65948): a click on a Bronze Power Crystal yanks it; the chunks around it give the staff its energy.
-- The Once and Future Team (65938): the door's bubble pops when the player comes to it.
-- The Never-Final Countdown (65962): Chromie's option credits it; the scenario behind it is not played.
-- Tumbling Through Time (70040): each of the three called by an option, then Nozdormu's own.
-- To the Future! (66028), To the... Past? (66033), On Your Mark... Get Set... (66660): the three portals stand beside Nozdormu, and a portal
-- back to him stands at each arrival, for any player at any time.
-- Resistance Isn't Futile (66030): the pocketwatch heals a fighter, who leaves and is back after 30 s.
-- Making Time (66031): the icicles carry the essence. The elite Primalists of the same loot are not spawned.
-- Murloc Motes (66035): a mote is drained by walking into it. Mugurlglrlgl! (66036, 66704): the Deathlings are hostile.
-- Deathwingurlugull! (70371, 70373): the hopper gives its credit by a click and carries nobody, so its enemy has the strength of one player's
-- fight on foot.
-- Temporal Tuning (66029), Temporal Two-ning (72519), Chromie Time (66039): the device tunes at a spell focus (2156), 20 yd around the
-- guides' point.
-- Race Through Time! (66038): the portal at each time's point leads to the next one, the last credits the race.
-- Back to the Future (66040): the Black Empire stands on Chromie's hill; each kill fills the bar.
-- Options whose menu the world data lacks carry the guides' option ids. Estimates: the options' texts, the places of creatures, motes and
-- chunks around the guides' points, their number and respawn, the ranges, and Deathwingurlugull's strength.

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (186711, 186499, 186931);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (185915, 192403, 192404);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (186652, 187341, 189844);
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=195209;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (187342, 190214, 191398, 191399, 191400, 194794, 194797);
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=196256, `Classification`=0 WHERE `entry`=195314;
UPDATE `creature_template_difficulty` SET `HealthModifier`=4 WHERE `Entry`=195314;

DELETE FROM `creature_template_addon` WHERE `entry`=187341;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES
(187341, 8);

DELETE FROM `gameobject_template` WHERE `entry` IN (9121460, 9121461, 9121462, 9121463, 9121464);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data1`, `Data3`, `AIName`) VALUES
(9121460, 10, 76125, 'Portal to the Temporal Conflux', 1.3, 0, 0, 0, 'SmartGameObjectAI'),
(9121461, 10, 76125, 'Time Portal', 1.3, 0, 0, 0, 'SmartGameObjectAI'),
(9121462, 10, 76125, 'Time Portal', 1.3, 0, 0, 0, 'SmartGameObjectAI'),
(9121463, 10, 76125, 'Time Portal', 1.3, 0, 0, 0, 'SmartGameObjectAI'),
(9121464, 8, 9510, 'Temporal Position - Spell Focus', 1, 2156, 20, 0, '');

DELETE FROM `spell_target_position` WHERE `ID` IN (363280, 363296, 369203);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(363280, 0, 0, 2512, 3104, 274, 85.2, 5.2),
(363296, 0, 0, 2512, 15538, 15510, 60, 0.42),
(369203, 0, 0, 2512, -1333, -2939, 1175, 2.8);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (383248, 386055);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(383248, 'spell_thaldraszus_temporal_crystal_chunk'),
(386055, 'spell_thaldraszus_temporal_crystal_chunk');

DELETE FROM `creature` WHERE `guid` IN (99994320, 99994321, 99994322, 99994323, 99994324, 99994325, 99994326, 99994327, 99994328, 99994329, 99994330, 99994331, 99994332, 99994333, 99994334, 99994335, 99994336, 99994337, 99994338, 99994339, 99994340, 99994341, 99994342, 99994343, 99994344, 99994345, 99994346, 99994347, 99994348, 99994349, 99994350, 99994351, 99994352, 99994353, 99994354, 99994355, 99994356, 99994357, 99994358, 99994359, 99994360, 99994361, 99994362, 99994363, 99994364, 99994365, 99994366, 99994367, 99994368, 99994369, 99994370, 99994371, 99994372, 99994373, 99994374, 99994375, 99994376, 99994377, 99994378, 99994379, 99994380, 99994381, 99994382, 99994383, 99994384, 99994385, 99994386, 99994387, 99994388, 99994389, 99994390, 99994391, 99994392, 99994393, 99994394, 99994395, 99994396, 99994397, 99994398, 99994399, 99994400, 99994401, 99994402, 99994403, 99994404, 99994405, 99994406, 99994407, 99994408, 99994409, 99994410, 99994411, 99994412, 99994413, 99994414, 99994415, 99994416, 99994417, 99994418, 99994419, 99994420, 99994421, 99994422, 99994423, 99994424, 99994425);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99994320, 189844, 2444, -1428, -3016, 1202.2, 0, 60),
(99994321, 187341, 2512, -1236.8, -2581, 1034.2, 0, 30),
(99994322, 187341, 2512, -1228, -2590, 1033.4, 0, 30),
(99994323, 187341, 2512, -1200.6, -2554.2, 1040.9, 0, 30),
(99994324, 187341, 2512, -1161.3, -2572.3, 1039.7, 0, 30),
(99994325, 187341, 2512, -1155, -2582, 1038.9, 0, 30),
(99994326, 187341, 2512, -1131, -2629.9, 1036.7, 0, 30),
(99994327, 187341, 2512, -1124, -2620, 1037.1, 0, 30),
(99994328, 187341, 2512, -1074.5, -2609.7, 1042.1, 0, 30),
(99994329, 187341, 2512, -1066, -2602, 1043.9, 0, 30),
(99994330, 187341, 2512, -1043.2, -2709.8, 1040.3, 0, 30),
(99994331, 187341, 2512, -1052, -2720, 1040.6, 0, 30),
(99994332, 187341, 2512, -1042.4, -2756.1, 1034.6, 0, 30),
(99994333, 187341, 2512, -1036, -2766, 1036.2, 0, 30),
(99994334, 187341, 2512, -1018, -2793.5, 1034.4, 0, 30),
(99994335, 187341, 2512, -1009, -2786, 1034.1, 0, 30),
(99994336, 187341, 2512, -955.2, -2749.6, 1039.2, 0, 30),
(99994337, 187341, 2512, -1016, -2957.7, 1057.7, 0, 30),
(99994338, 187341, 2512, -1024, -2950, 1053.5, 0, 30),
(99994339, 194794, 2512, -1047.4, -2590, 1047, 1, 45),
(99994340, 194797, 2512, -1030, -2592, 1049.5, 1, 45),
(99994341, 194797, 2512, -1000, -2590, 1051.5, 1, 45),
(99994342, 194794, 2512, -1236.8, -2545, 1043.8, 1, 45),
(99994343, 194797, 2512, -1215, -2528, 1048, 1, 45),
(99994344, 194797, 2512, -1200, -2520, 1048.8, 1, 45),
(99994345, 194794, 2512, -970.4, -2867, 1048.1, 1, 45),
(99994346, 194797, 2512, -955, -2850, 1048, 1, 45),
(99994347, 194797, 2512, -988, -2853, 1044.8, 1, 45),
(99994348, 194794, 2512, -990, -2882, 1054.2, 1, 45),
(99994349, 194797, 2512, -960, -2700, 1059, 1, 45),
(99994350, 194797, 2512, -982, -2688, 1054.8, 1, 45),
(99994351, 194794, 2512, -1000, -2668, 1052.2, 1, 45),
(99994352, 194797, 2512, -1100, -2556, 1043.9, 1, 45),
(99994353, 194797, 2512, -1130, -2548, 1044.8, 1, 45),
(99994354, 194794, 2512, -1180, -2602, 1038.2, 1, 45),
(99994355, 194797, 2512, -1090, -2650, 1041, 1, 45),
(99994356, 186652, 2512, 3006.3, 259.3, 84.9, 0, 20),
(99994357, 186652, 2512, 3017.5, 227.3, 82.5, 0, 20),
(99994358, 186652, 2512, 3078.5, 222.3, 85.1, 0, 20),
(99994359, 186652, 2512, 3067.6, 190.9, 82.4, 0, 20),
(99994360, 186652, 2512, 3107.6, 171.8, 76.8, 0, 20),
(99994361, 186652, 2512, 3100.9, 119.6, 71.7, 0, 20),
(99994362, 186652, 2512, 3140.2, 109.5, 73.6, 0, 20),
(99994363, 186652, 2512, 3188.8, 158.3, 77.3, 0, 20),
(99994364, 186652, 2512, 3200.4, 193.7, 74.3, 0, 20),
(99994365, 186652, 2512, 3186.2, 246.4, 81.8, 0, 20),
(99994366, 186652, 2512, 3207.8, 304.1, 81.6, 0, 20),
(99994367, 186652, 2512, 3177.2, 344.5, 80.4, 0, 20),
(99994368, 186652, 2512, 3146.5, 342.3, 81.8, 0, 20),
(99994369, 186652, 2512, 3150, 210, 79.3, 0, 20),
(99994370, 186652, 2512, 3130, 150, 74.4, 0, 20),
(99994371, 186652, 2512, 3170, 290, 81.2, 0, 20),
(99994372, 187342, 2512, 3150, 240, 76.4, 2, 20),
(99994373, 187342, 2512, 3155, 255, 82.5, 2, 20),
(99994374, 187342, 2512, 3150, 264, 82.7, 2, 20),
(99994375, 187342, 2512, 3162, 245, 82.5, 2, 20),
(99994376, 187342, 2512, 3006, 248, 85.4, 2, 20),
(99994377, 187342, 2512, 3014, 268, 84.6, 2, 20),
(99994378, 187342, 2512, 2996, 252, 84, 2, 20),
(99994379, 187342, 2512, 3022, 236, 83.6, 2, 20),
(99994380, 187342, 2512, 3030, 220, 82.7, 2, 20),
(99994381, 187342, 2512, 3070, 200, 83.6, 2, 20),
(99994382, 187342, 2512, 3085, 212, 84, 2, 20),
(99994383, 187342, 2512, 3095, 190, 81.7, 2, 20),
(99994384, 187342, 2512, 3110, 180, 78.5, 2, 20),
(99994385, 187342, 2512, 3100, 165, 76.1, 2, 20),
(99994386, 187342, 2512, 3120, 160, 75.1, 2, 20),
(99994387, 187342, 2512, 3146, 333, 81.7, 2, 20),
(99994388, 187342, 2512, 3155, 345, 81.9, 2, 20),
(99994389, 187342, 2512, 3140, 352, 83.7, 2, 20),
(99994390, 187342, 2512, 3167, 335, 81.5, 2, 20),
(99994391, 187342, 2512, 3195, 202, 75.4, 2, 20),
(99994392, 187342, 2512, 3205, 185, 74.9, 2, 20),
(99994393, 187342, 2512, 3190, 175, 76.1, 2, 20),
(99994394, 187342, 2512, 3180, 162, 76.9, 2, 20),
(99994395, 187342, 2512, 3215, 300, 80.7, 2, 20),
(99994396, 187342, 2512, 3200, 293, 80.3, 2, 20),
(99994397, 187342, 2512, 3195, 250, 80.9, 2, 20),
(99994398, 187342, 2512, 3145, 117, 73.5, 2, 20),
(99994399, 187342, 2512, 3095, 127, 71.2, 2, 20),
(99994400, 187342, 2512, 3110, 113, 72.9, 2, 20),
(99994401, 187342, 2512, 3060, 180, 80.4, 2, 20),
(99994402, 190214, 2512, 3166, 262, 82.5, 2, 30),
(99994403, 190214, 2512, 3010, 238, 84, 2, 30),
(99994404, 190214, 2512, 3078, 184, 81, 2, 30),
(99994405, 190214, 2512, 3184, 344, 80.2, 2, 30),
(99994406, 190214, 2512, 3180, 190, 76, 2, 30),
(99994407, 190214, 2512, 3210, 312, 81, 2, 30),
(99994408, 190214, 2512, 3128, 125, 73, 2, 30),
(99994409, 190214, 2512, 3040, 236, 83, 2, 30),
(99994410, 190214, 2512, 3115, 148, 75, 2, 30),
(99994411, 190214, 2512, 3188, 232, 79, 2, 30),
(99994412, 190214, 2512, 3142, 322, 82, 2, 30),
(99994413, 190214, 2512, 3205, 268, 81, 2, 30),
(99994414, 195209, 2512, 3118.1, 272.7, 84.6, 0, 30),
(99994415, 195314, 2512, 3367.2, 271.6, 57.9, 3.1, 60),
(99994416, 191398, 2512, -950, 7440, 711.4, 4.7, 30),
(99994417, 191398, 2512, -915, 7430, 711.6, 4.7, 30),
(99994418, 191398, 2512, -980, 7440, 713.4, 4.7, 30),
(99994419, 191400, 2512, -962, 7435, 711.4, 4.7, 30),
(99994420, 191400, 2512, -945, 7428, 711.3, 4.7, 30),
(99994421, 191400, 2512, -970, 7420, 711.2, 4.7, 30),
(99994422, 191400, 2512, -925, 7418, 711, 4.7, 30),
(99994423, 191400, 2512, -912, 7415, 711, 4.7, 30),
(99994424, 191399, 2512, -990, 7400, 716.3, 0, 30),
(99994425, 191399, 2512, -985, 7385, 719.6, 0, 30);

DELETE FROM `gameobject` WHERE `guid` IN (99942320, 99942321, 99942322, 99942323, 99942324, 99942325, 99942326, 99942327, 99942328, 99942329, 99942330, 99942331, 99942332, 99942333, 99942334, 99942335, 99942336, 99942337, 99942338, 99942339, 99942340, 99942341);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99942320, 379055, 2444, -1344.9, -2939, 1174.7, 0, 1, 10, 255, 1),
(99942321, 379054, 2444, -1334.2, -2954.2, 1174.5, 0, 1, 10, 255, 1),
(99942322, 379058, 2444, -1341.6, -2948.1, 1174.6, 0, 1, 10, 255, 1),
(99942323, 379166, 2444, -1397, -2801, 1164, 0, 1, 10, 255, 1),
(99942324, 379164, 2444, -1401, -2791, 1164.2, 0, 1, 10, 255, 1),
(99942325, 379165, 2444, -1409, -2791, 1164.2, 0, 1, 10, 255, 1),
(99942326, 379166, 2444, -1412, -2799, 1163.8, 0, 1, 10, 255, 1),
(99942327, 379166, 2444, -1219, -3032, 1164, 0, 1, 10, 255, 1),
(99942328, 379164, 2444, -1222, -3027, 1163.9, 0, 1, 10, 255, 1),
(99942329, 379165, 2444, -1230, -3030, 1163.9, 0, 1, 10, 255, 1),
(99942330, 379166, 2444, -1232, -3038, 1163.8, 0, 1, 10, 255, 1),
(99942331, 9121460, 2512, -1337, -2932, 1175.2, 0, 1, 10, 255, 1),
(99942332, 9121460, 2512, 3102.8, 277.8, 85.7, 0, 1, 10, 255, 1),
(99942333, 9121460, 2512, 15531, 15518, 59.8, 0, 1, 10, 255, 1),
(99942334, 9121460, 2512, -1300, 7430, 750.7, 0, 1, 10, 255, 1),
(99942335, 9121460, 2512, -945, 7412, 711.2, 0, 1, 10, 255, 1),
(99942336, 9121464, 2512, -1202, -2641, 1032.7, 0, 1, 10, 255, 1),
(99942337, 9121464, 2512, 3264, 175.5, 73.8, 0, 1, 10, 255, 1),
(99942338, 9121464, 2512, -943.5, 7399.6, 711.4, 0, 1, 10, 255, 1),
(99942339, 9121461, 2512, 15968.3, 15878.9, 93, 0, 1, 10, 255, 1),
(99942340, 9121462, 2512, -7950.2, 1378.3, 3, 0, 1, 10, 255, 1),
(99942341, 9121463, 2512, 960.6, 2096.7, 297.7, 0, 1, 10, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (183972, 186499, 186711, 186931);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(183972, 10183972),
(186499, 10186499),
(186711, 10186711),
(186931, 10186931);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10183972, 10186499, 10186711, 10186931);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10183972, 16777215),
(10186499, 16777215),
(10186711, 16777215),
(10186931, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10183972, 10186499, 10186711, 10186931);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10183972, 54696, 0, 'I''m ready. Let''s stop Eternus.', 1),
(10186499, 54816, 0, 'I''m ready. Create the portal!', 1),
(10186711, 54696, 0, 'I''m ready. Let''s stop Eternus.', 1),
(10186931, 55840, 0, 'I am ready to begin.', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (185915, 186499, 186652, 186711, 186931, 187341, 189844, 192403, 192404, 195209);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (9121460, 9121461, 9121462, 9121463);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(186711, 0, 10, 0, 10, 2, 30, 0, 0, 1, 33, 186432, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Chromie - Player within 30 yd - Credit'),
(186711, 0, 0, 1, 62, 10186711, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Chromie - On option - Close gossip'),
(186711, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 186726, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Chromie - Linked - Credit'),
(185915, 0, 0, 1, 62, 28725, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - On option - Close gossip'),
(185915, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 185915, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - Linked - Credit'),
(192403, 0, 0, 1, 62, 28723, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - On option - Close gossip'),
(192403, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 192403, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - Linked - Credit'),
(192404, 0, 0, 1, 62, 28726, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - On option - Close gossip'),
(192404, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 192404, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Called to Nozdormu - Linked - Credit'),
(186931, 0, 0, 1, 62, 10186931, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Nozdormu - On option - Close gossip'),
(186931, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 186931, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Nozdormu - Linked - Credit'),
(186499, 0, 0, 1, 62, 10186499, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Chromie - On option - Close gossip'),
(186499, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 186499, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Chromie - Linked - Credit'),
(187341, 0, 0, 1, 8, 375361, 0, 0, 0, 0, 33, 187341, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Injured Resistance Fighter - On hit by Restoring - Credit'),
(187341, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1500, 30, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Injured Resistance Fighter - Linked - Leave'),
(186652, 0, 0, 1, 10, 2, 6, 0, 0, 1, 33, 186652, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Temprgrlglr Mote - Player within 6 yd - Credit'),
(186652, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Temprgrlglr Mote - Linked - Drained'),
(195209, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 195015, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Murloc Hopper - On gossip hello - Credit'),
(9121460, 1, 0, 0, 64, 0, 0, 0, 0, 0, 62, 2444, 0, 0, 0, 0, 0, 7, -1351, -2957, 1174.5, 5.7, 'Portal to the Temporal Conflux - On use - Teleport'),
(9121461, 1, 0, 0, 64, 0, 0, 0, 0, 0, 62, 2512, 0, 0, 0, 0, 0, 7, -7940, 1370, 2.5, 2.4, 'Time Portal - On use - Teleport to the second time'),
(9121462, 1, 0, 0, 64, 0, 0, 0, 0, 0, 62, 2512, 0, 0, 0, 0, 0, 7, 955, 2090, 298.4, 0.8, 'Time Portal - On use - Teleport to the third time'),
(9121463, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 190853, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Time Portal - On use - Credit the end of the race'),
(9121463, 1, 1, 0, 64, 0, 0, 0, 0, 0, 62, 2512, 0, 0, 0, 0, 0, 7, -1304, 7422, 750.5, 2.4, 'Time Portal - On use - Teleport to Andantenormu');

-- On its own timer: a flier who lands on the door and stands still is seen too.
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(189844, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 189844, 18, 25, 'Temple door bubble - Every 1 s, players within 25 yd - Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10183972 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10186499 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10186711 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10186931 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=186652 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=187341 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=189844 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=11 AND `SourceEntry`=186711 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10183972, 0, 0, 0, 9, 0, 65962, 0, 0, 0, '', 'Chromie - while the quest is taken'),
(15, 10183972, 0, 0, 0, 48, 0, 423650, 0, 0, 0, '', 'Chromie - until credited'),
(15, 10186499, 0, 0, 0, 9, 0, 66040, 0, 0, 0, '', 'Chromie - while the quest is taken'),
(15, 10186499, 0, 0, 0, 48, 0, 428369, 0, 0, 0, '', 'Chromie - until credited'),
(15, 10186711, 0, 0, 0, 9, 0, 65962, 0, 0, 0, '', 'Chromie - while the quest is taken'),
(15, 10186711, 0, 0, 0, 48, 0, 423650, 0, 0, 0, '', 'Chromie - until credited'),
(15, 10186931, 0, 0, 0, 9, 0, 70040, 0, 0, 0, '', 'Nozdormu - while the quest is taken'),
(15, 10186931, 0, 0, 0, 48, 0, 429743, 0, 1, 0, '', 'Nozdormu - once the three are called'),
(15, 10186931, 0, 0, 0, 48, 0, 429744, 0, 1, 0, '', 'Nozdormu - once the three are called'),
(15, 10186931, 0, 0, 0, 48, 0, 429745, 0, 1, 0, '', 'Nozdormu - once the three are called'),
(15, 10186931, 0, 0, 0, 48, 0, 429746, 0, 0, 0, '', 'Nozdormu - until credited'),
(22, 1, 186652, 0, 0, 9, 0, 66035, 0, 0, 0, '', 'Temprgrlglr Mote - while the quest is taken'),
(22, 1, 187341, 0, 0, 9, 0, 66030, 0, 0, 0, '', 'Injured Resistance Fighter - while the quest is taken'),
(22, 11, 186711, 0, 0, 9, 0, 65935, 0, 0, 0, '', 'Chromie - while the quest is taken'),
(22, 11, 186711, 0, 0, 48, 0, 427507, 0, 0, 0, '', 'Chromie - until credited');
