-- The Venomous Abyss (map 3004), The Soulcoilers: the Blood Sacrifice Altar, the door to the Pit of Fangs and the Waystone
-- inside it (docs/reference/venomous-abyss-lfr-wing1.md, 5:58-7:05).
-- - The door: the shut carved door at the head of the stair down to The Twin Fangs. The navmesh's narrow passage there
-- runs x 457..471, walkable y -6..6, floor z 510.7 (the room before it x 436..456, y -24..24); the door stands at its
-- west face, x 458. No sniff of ours carries it: a private door (type 0) with the raid's serpent door model (display
-- 127159, the Soulcoilers doors' model), spawned shut, not selectable; instance_the_venomous_abyss opens it four seconds
-- after the Blood Sacrificed bar reaches 100, kept in the save as PitOfFangsDoorOpen.
-- - Blood Sacrifice Altar 266208 (CreatureXUiWidgetSet 2135: UiWidget 8093 "Blood Sacrificed", world state 31579): in
-- the room before the door, south of the door's axis (frame 0606: the door stands behind the altar on its right).
-- A click casts Sacrifice 1296697 from the clicker (cast_flags 1: the clicker casts, the altar is the target); its
-- dummy effect targets the nearest altar (ImplicitTarget 38, the condition below). Position APPROXIMATE.
-- - The Venomfang Juggernaut that guards the door (frame 0645: its corpse at the door). Position APPROXIMATE.
-- - Waystone 247012 (aura 1246125 from its addon, as Den of Nalorakk's) on the ledge just inside the door on the left
-- (frame 0649), and world_safe_locs 918230 on the landing beside it: the checkpoint once the door is open.
-- Position APPROXIMATE.
-- The altar is clicked (UNIT_NPC_FLAG_SPELLCLICK); the instance script clears the flag when the bar is full.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=1296697;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 1296697, 0, 0, 31, 0, 3, 266208, 0, '', 'Sacrifice - target Blood Sacrifice Altar');

DELETE FROM `creature` WHERE `guid` IN (99823000, 99823001, 99823002);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99823000, 266208, 3004, '14,15,16,17', 448, -10, 511.34, 0, 7200),
(99823001, 261477, 3004, '14,15,16,17', 452, 6, 510.86, 3.14, 7200),
(99823002, 247012, 3004, '14,15,16,17', 474, 18, 512.85, 4.71, 7200);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=266208;

DELETE FROM `gameobject` WHERE `guid`=99823000;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99823000, 99138507, 3004, '14,15,16,17', 458, 510.7, 1, 300, 255, 1);

DELETE FROM `gameobject_template` WHERE `entry`=99138507;
INSERT INTO `gameobject_template` (`entry`, `displayId`, `name`) VALUES
(99138507, 127159, 'Pit of Fangs Door');

DELETE FROM `gameobject_template_addon` WHERE `entry`=99138507;
INSERT INTO `gameobject_template_addon` (`entry`, `flags`) VALUES
(99138507, 48);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=266208;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(266208, 1296697, 1);

DELETE FROM `spell_script_names` WHERE `spell_id`=1296697;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296697, 'spell_venomous_abyss_sacrifice');

DELETE FROM `world_safe_locs` WHERE `ID`=918230;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(918230, 3004, 473, 8, 510.07, 0, 'The Venomous Abyss - the Waystone inside the Pit of Fangs door, APPROXIMATE');

DELETE FROM `world_state` WHERE `ID`=31579;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(31579, 0, '3004', 'The Venomous Abyss - Blood Sacrificed (UiWidget 8093, 0-100)');
