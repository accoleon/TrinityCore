-- The Venomous Abyss (map 3004), The Soulcoilers: the Blood Sacrifice Altar, the door to the Pit of Fangs and the Waystone
-- inside it (docs/reference/venomous-abyss-lfr-wing1.md, 5:58-7:05).
-- - The door: the shut carved door at the head of the stair down to The Twin Fangs. The navmesh's narrow passage there
--   runs x 457..471, walkable y -6..6, floor z 510.7 (the room before it x 436..456, y -24..24); the door stands at its
--   west face, x 458. No sniff of ours carries it: a private door (type 0) with the raid's serpent door model (display
--   127159, the Soulcoilers doors' model), spawned shut, not selectable; instance_the_venomous_abyss opens it four seconds
--   after the Blood Sacrificed bar reaches 100, kept in the save as PitOfFangsDoorOpen.
-- - Blood Sacrifice Altar 266208 (CreatureXUiWidgetSet 2135: UiWidget 8093 "Blood Sacrificed", world state 31579): in
--   the room before the door, south of the door's axis (frame 0606: the door stands behind the altar on its right).
--   A click casts Sacrifice 1296697 from the clicker (cast_flags 1: the clicker casts, the altar is the target); its
--   dummy effect targets the nearest altar (ImplicitTarget 38, the condition below). Position APPROXIMATE.
-- - The Venomfang Juggernaut that guards the door (frame 0645: its corpse at the door). Position APPROXIMATE.
-- - Waystone 247012 (aura 1246125 from its addon, as Den of Nalorakk's) on the ledge just inside the door on the left
--   (frame 0649), and world_safe_locs 918230 on the landing beside it: the checkpoint once the door is open.
--   Position APPROXIMATE.
DELETE FROM `gameobject_template` WHERE `entry`=99138507;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(99138507, 0, 127159, 'Pit of Fangs Door', 1, '', 0);
DELETE FROM `gameobject_template_addon` WHERE `entry`=99138507;
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES
(99138507, 0, 48);

SET @OGUID := 99823000;
DELETE FROM `gameobject` WHERE `guid`=@OGUID;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID,99138507,3004,0,0,'14,15,16,17',0,0,0,-1,458.0,0,510.7,0,0,0,0,1,300,255,1,'',NULL,0);

SET @CGUID := 99823000;
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID AND @CGUID+2;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,266208,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,448.0,-10.0,511.34,0,7200,0,0,0,0),
(@CGUID+1,261477,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,452.0,6.0,510.86,3.14,7200,0,0,0,0),
(@CGUID+2,247012,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,474.0,18.0,512.85,4.71,7200,0,0,0,0);

-- The altar is clicked (UNIT_NPC_FLAG_SPELLCLICK); the instance script clears the flag when the bar is full.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=266208;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=266208;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(266208,1296697,1,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=1296697;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,1296697,0,0,31,0,3,266208,0,0,0,0,'','Sacrifice - target Blood Sacrifice Altar');

DELETE FROM `spell_script_names` WHERE `spell_id`=1296697;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1296697,'spell_venomous_abyss_sacrifice');

DELETE FROM `world_state` WHERE `ID`=31579;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `AreaIDs`, `ScriptName`, `Comment`) VALUES
(31579, 0, '3004', NULL, '', 'The Venomous Abyss - Blood Sacrificed (UiWidget 8093, 0-100)');

DELETE FROM `world_safe_locs` WHERE `ID`=918230;
INSERT INTO `world_safe_locs` (`ID`,`MapID`,`LocX`,`LocY`,`LocZ`,`Facing`,`Comment`) VALUES
(918230,3004,473.0,8.0,510.07,0,'The Venomous Abyss - the Waystone inside the Pit of Fangs door, APPROXIMATE');
