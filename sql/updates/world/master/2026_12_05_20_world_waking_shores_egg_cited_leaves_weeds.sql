-- Egg-cited for the Future (quest 66788, Mother Elion 185904) at the Ruby Lifeshrine, The Waking Shores: the world data
-- spawns neither its Fallen Leaves (gameobject 377230, "Sweep 2", objective 427984 / creature 190803) nor its
-- Overgrown Weeds (gameobject 377231, "Pull 3", objective 427985 / creature 191277), and the Ruby Shrineguard 191126
-- has no spellclick for its "Polish" (objective 427987 / creature 190800).
-- Both goobers are player-cast, per-player multi-interact (Data23, Data20). Fallen Leaves casts 374685 Kill Credit:
-- Fallen Leaves (KILL_CREDIT 190803). Overgrown Weeds casts 375390 Pulling Weeds, whose pull credit 374683
-- (KILL_CREDIT 190801 + 191277) spell_waking_shores_pulling_weeds casts once the user walks away from the weeds.
-- Spawns: the reference data's map 2444 rows, the same points and rotations.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99470130 AND 99470135;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470130,377230,2444,13644,13727,'0',0,0,0,-1,1737.02,-244.05,337.851,3.09537,0,0,0.999733,0.0231084,300,255,1,'',NULL,0),       -- Fallen Leaves
(99470131,377230,2444,13644,13727,'0',0,0,0,-1,1713.04,-253.72,337.188,5.54494,0,0,-0.360797,0.932644,300,255,1,'',NULL,0),      -- Fallen Leaves
(99470132,377230,2444,13644,13727,'0',0,0,0,-1,1741.09,-258.598,337.852,1.85494,0,0,-0.800105,-0.59986,300,255,1,'',NULL,0),     -- Fallen Leaves
(99470133,377231,2444,13644,13727,'0',0,0,0,-1,1721.93,-248.366,337.514,3.84169,-0.279871,0.0326624,-0.912156,0.297618,300,255,1,'',NULL,0), -- Overgrown Weeds
(99470134,377231,2444,13644,13727,'0',0,0,0,-1,1735.73,-264.889,337.852,2.8714,0,0,-0.990889,-0.134685,300,255,1,'',NULL,0),     -- Overgrown Weeds
(99470135,377231,2444,13644,13727,'0',0,0,0,-1,1701.3,-258.999,333.378,3.30862,0,0,-0.996515,0.0834186,300,255,1,'',NULL,0);     -- Overgrown Weeds

-- Pulling Weeds' effect 0 targets the nearby gameobject by entry (TARGET_GAMEOBJECT_NEARBY_ENTRY): without a condition
-- the search finds no target and the whole cast fails (SPELL_FAILED_BAD_IMPLICIT_TARGETS).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=375390;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,375390,0,0,31,0,5,377231,0,'',0,0,0,'','Pulling Weeds targets Overgrown Weeds');

DELETE FROM `spell_script_names` WHERE `spell_id`=375390 AND `ScriptName`='spell_waking_shores_pulling_weeds';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(375390,'spell_waking_shores_pulling_weeds');

-- Ruby Shrineguard: the clicker casts 375269 Polishing Ruby Shrineguard on it (KILL_CREDIT 190800 to the caster).
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=191126;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=191126 AND `spell_id`=375269;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(191126,375269,1,0);
