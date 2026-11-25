-- Nalorakk (246404, DungeonEncounter 3209) Normal abilities: Echoing Maul, Fury of the War God (Concussive Shock, Echoes of
-- Nalorakk charging Zul'jarra) and Forceful Roar. Overwhelming Onslaught, Defensive Stance and Forceful Slam are Mythic only.
UPDATE `creature_template` SET `ScriptName`='npc_nalorakk_zuljarra' WHERE `entry`=246409;
-- The sniffed Echo template is faction 35; the Echoes are hostile adds the party can kill ("an Echo left alive").
UPDATE `creature_template` SET `ScriptName`='npc_nalorakk_echo', `faction`=16 WHERE `entry`=247301;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_nalorakk_echoing_maul','spell_nalorakk_fury_charge','spell_nalorakk_fury_impact','spell_nalorakk_forceful_roar');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1242860,'spell_nalorakk_echoing_maul'),
(1243011,'spell_nalorakk_fury_charge'),
(1243025,'spell_nalorakk_fury_impact');

-- Fury of the War God (1243011) effect 0 targets TARGET_UNIT_DEST_AREA_ENTRY (100 yd): Zul'jarra.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=1243011;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,1243011,0,0,51,0,5,246409,11000494,'',0,0,0,'','Fury of the War God - effect 0 targets the arena Zul''jarra (spawn 11000494)');

-- Forceful Roar (1255385) effect 179 names areatrigger 39693, which has no create properties row. Spell effect 179 looks the
-- row up as (EffectMiscValue, IsCustom = 0), so the rows are IsCustom = 0 with the DB2 id: a 30 yd server-side sphere that
-- pushes the players inside it away from its centre for the spell's 3 s duration (AreaTriggerAI at_nalorakk_forceful_roar).
DELETE FROM `areatrigger_create_properties` WHERE `Id`=39693;
DELETE FROM `areatrigger_template` WHERE `Id`=39693;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`ActionSetId`,`ActionSetFlags`,`VerifiedBuild`) VALUES
(39693,0,1,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`MaxSummons`,`MaxUnits`,`PositionalSoundKitId`,`TimeToTargetScale`,`Speed`,`SpeedIsTime`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`Roll`,`Pitch`,`Yaw`,`TargetRoll`,`TargetPitch`,`TargetYaw`,`ScriptName`,`VerifiedBuild`) VALUES
(39693,0,39693,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,30,30,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_nalorakk_forceful_roar',0);
