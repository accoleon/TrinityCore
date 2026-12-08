-- Tome-ward Bound: the Tome of Spellflinging Kalecgos brings out of the Azure Archives lies beside him. A player on the
-- quest rides it by spell click (Riding Spellbook: the click credit and the linked summon of the controlled tome, which
-- seats its summoner). The ridden tome's bar is Tome Charge and Arcane Blast. The three Brackenhide Putrifiers that
-- hold the barrier around the Twisted Ancient count for the quest's Putrifier objective as well as their own hidden one;
-- they and the Ancient stand where the guide places them, in the Brackenhide army below the ridge.

-- The tome to click, beside Kalecgos on the ridge
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=191636;

DELETE FROM `creature` WHERE `guid`=99615800;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99615800,191636,2444,0,0,'0',0,0,0,-1,0,0,-3631.0,3671.5,207.93,3.4,30,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=191636;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(191636,376316,1,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=191636 AND `SourceEntry`=376316;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,191636,376316,0,0,47,0,65848,8,0,'',0,0,0,'','Tome of Spellflinging - Riding Spellbook - only while Tome-ward Bound is incomplete');

-- The ridden tome: a ground vehicle its rider steers, with its two spells on the bar. Control Spellbook's effect value
-- is the ride spell that seats its summoner.
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=5380;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`,`EffectValueType`) VALUES
(5380,4);

UPDATE `creature_template` SET `VehicleId`=7766, `speed_run`=2.0, `ScriptName`='npc_azure_span_tome_of_spellflinging' WHERE `entry`=191638;

DELETE FROM `creature_template_spell` WHERE `CreatureID`=191638;
INSERT INTO `creature_template_spell` (`CreatureID`,`Index`,`Spell`,`VerifiedBuild`) VALUES
(191638,0,376439,0),
(191638,1,376389,0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (376389,376439);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(376389,'spell_azure_span_tome_arcane_blast'),
(376439,'spell_azure_span_tome_charge');

-- The barrier Putrifiers count for the Putrifier objective
UPDATE `creature_template` SET `KillCredit1`=196496 WHERE `entry` IN (186363,196492,196493);

-- The Putrifiers and the Ancient at the guide's points
UPDATE `creature` SET `position_x`=-3715.7, `position_y`=3755.0, `position_z`=155.92, `orientation`=0.8 WHERE `guid`=99030429 AND `id`=196492;
UPDATE `creature` SET `position_x`=-3688.2, `position_y`=3844.3, `position_z`=132.70, `orientation`=5.4 WHERE `guid`=99030428 AND `id`=196493;
UPDATE `creature` SET `position_x`=-3662.7, `position_y`=3816.0, `position_z`=134.21, `orientation`=3.6 WHERE `guid`=99030430 AND `id`=186194;
