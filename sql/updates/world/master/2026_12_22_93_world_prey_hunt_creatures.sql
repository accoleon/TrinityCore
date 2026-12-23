-- Prey hunts: the Hunt Table in Astalor's Sanctum and the creatures and objects of a hunt (zone_quel_thalas_prey_hunt.cpp).

-- Hunt Table 245824: Silvermoon City 56.77, 65.35 on UiMap 2393, on the lower floor (area 16634).
-- Its script opens the adventure map itself (GossipNPCOption 59105, UiMap 2561). The client is told of the gossip flag
-- only for a creature with a gossip menu, so it takes the Quel'Thalas adventure map menu 38539.
SET @CGUID := 12198000;
DELETE FROM `creature` WHERE `guid`=@CGUID+0;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,245824,0,0,0,'0',0,0,0,-1,0,0,8549.00,-4928.50,25.31,2.16,120,0,0,0,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `ScriptName`='npc_prey_hunt_table' WHERE `entry`=245824;
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=245824;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES (245824,38539,0);

-- Charged Anguish Crystal, Minor Coalescing Anguish and the fifteen traps are used by a spellclick cast of the hunter.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry` IN (249029,257203,247042,247053) OR `entry` BETWEEN 247070 AND 247082;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (249029,257203,247042,247053) OR `npc_entry` BETWEEN 247070 AND 247082 OR `npc_entry` BETWEEN 247334 AND 247363;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`)
SELECT `entry`, CASE WHEN `entry`=249029 THEN 1248063 WHEN `entry`=257203 THEN 1270993 ELSE 1242005 END, 1, 0 FROM `creature_template` WHERE `entry` IN (249029,257203,247042,247053) OR `entry` BETWEEN 247070 AND 247082;

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_prey_use_hunt_object';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1248063,'spell_prey_use_hunt_object'),
(1270993,'spell_prey_use_hunt_object'),
(1242005,'spell_prey_use_hunt_object'),
(1260432,'spell_prey_use_hunt_object');

-- The ambushers 247334-247363 take Riposte 1260432 from a spellclick; PreyHuntMgr gives them the npcflag only then.
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`)
SELECT `entry`, 1260432, 1, 0 FROM `creature_template` WHERE `entry` BETWEEN 247334 AND 247363;
UPDATE `creature_template` SET `ScriptName`='npc_prey_ambusher' WHERE `entry` BETWEEN 247334 AND 247363 AND `ScriptName`='';

UPDATE `gameobject_template` SET `ScriptName`='go_prey_remnant_of_anguish' WHERE `entry`=555631;

-- Levels: the content tuning of the hunt quests (80-90).
UPDATE `creature_template_difficulty` SET `ContentTuningID`=5224 WHERE `ContentTuningID`=0 AND (`Entry` BETWEEN 247334 AND 247363 OR `Entry` IN (246510,246516,257205));

-- Personal Phase - Aura 1248794 puts the hunter into phase 27237 for the crystal; phase 169 keeps the unphased world in
-- sight during the final part of the hunt (Final Strike 1259096).
DELETE FROM `phase_area` WHERE `PhaseId`=169 AND `AreaId` IN (15968,15947,15355,15458);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(15968,169,'Eversong Woods - Prey hunt, final part'),
(15947,169,'Zul''Aman - Prey hunt, final part'),
(15355,169,'Harandar - Prey hunt, final part'),
(15458,169,'Voidstorm - Prey hunt, final part');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=169 AND `SourceEntry` IN (15968,15947,15355,15458);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(26,169,15968,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)'),
(26,169,15947,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)'),
(26,169,15355,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)'),
(26,169,15458,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)');
