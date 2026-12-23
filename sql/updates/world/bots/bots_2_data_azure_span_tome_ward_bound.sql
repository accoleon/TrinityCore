-- Tome-ward Bound: the Tome of Spellflinging Kalecgos brings out of the Azure Archives lies beside him. A player on the
-- quest rides it by spell click (Riding Spellbook: the click credit and the linked summon of the controlled tome, which
-- seats its summoner). The ridden tome's bar is Tome Charge and Arcane Blast. The three Brackenhide Putrifiers that
-- hold the barrier around the Twisted Ancient count for the quest's Putrifier objective as well as their own hidden one;
-- they and the Ancient stand where the guide places them, in the Brackenhide army below the ridge.
-- The tome to click, beside Kalecgos on the ridge
-- The ridden tome: a ground vehicle its rider steers, with its two spells on the bar. Control Spellbook's effect value
-- is the ride spell that seats its summoner.
-- The barrier Putrifiers count for the Putrifier objective
-- The Putrifiers and the Ancient at the guide's points

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=191636 AND `SourceEntry`=376316;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 191636, 376316, 0, 0, 47, 0, 65848, 8, 0, '', 'Tome of Spellflinging - Riding Spellbook - only while Tome-ward Bound is incomplete');

DELETE FROM `creature` WHERE `guid`=99615800;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `curHealthPct`) VALUES
(99615800, 191636, 2444, -3631, 3671.5, 207.93, 3.4, 30, 100);

UPDATE `creature_template` SET `KillCredit1`=196496, `AIName`='SmartAI' WHERE `entry`=186363;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=191636;
UPDATE `creature_template` SET `faction`=35, `speed_run`=2, `VehicleId`=7766, `ScriptName`='npc_azure_span_tome_of_spellflinging' WHERE `entry`=191638;
UPDATE `creature_template` SET `KillCredit1`=196496, `faction`=16 WHERE `entry` IN (196492, 196493);

DELETE FROM `creature_template_spell` WHERE `CreatureID`=191638;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(191638, 0, 376439),
(191638, 1, 376389);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=191636;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(191636, 376316, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (376389, 376439);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(376389, 'spell_azure_span_tome_arcane_blast'),
(376439, 'spell_azure_span_tome_charge');

DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=5380;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(5380, 4);
