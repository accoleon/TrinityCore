-- Prey hunts: the thirty targets on Hard and Nightmare in all four zones.

-- Slayer's Rise, where the Nightmare hunts of Voidstorm end, lies beside area 15458 in the zone area 16648.
UPDATE `prey_hunt_zone` SET `AreaID`=16648 WHERE `Zone`=4;
DELETE FROM `phase_area` WHERE `PhaseId`=169 AND `AreaId` IN (15959,16649);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(15959,169,'Slayer''s Rise - Prey hunt, final part'),
(16649,169,'Masters'' Perch - Prey hunt, final part');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=169 AND `SourceEntry` IN (15959,16649);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(26,169,15959,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)'),
(26,169,16649,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)');

-- Estimates: no source gives an amount. Hard and Nightmare "require more objectives to be completed" than Normal (Wowhead
-- guide), and the measured Nightmare hunt (docs/reference/prey-consul-nebulor.md) needed at least seven progress events, a
-- world quest and a survived ambush among them: 34 + 20 + 5 events of 14 to 18 reach 124 to 144. The amounts per activity
-- are those of Normal.
DELETE FROM `prey_hunt_value` WHERE `Difficulty` IN (2,3);
INSERT INTO `prey_hunt_value` (`Difficulty`,`MaxProgress`,`RareKill`,`Treasure`,`WorldQuest`,`CoalescingAnguish`,`TrapDisarmed`,`RemnantOfAnguish`,`AmbushSurvived`,`Riposte`,`AmbushLost`,`AmbushChance`,`TrapAmbushChance`,`TrapDamage`,`DisarmedTrapChance`,`ObjectCount`,`ObjectInterval`,`ObjectMinDistance`,`ObjectMaxDistance`,`RemnantCurrency`) VALUES
(2,120,20,15,34,18,14,8,20,10,10,4,25,10,50,3,15,35,80,5),
(3,140,20,15,34,18,14,8,20,10,10,4,25,10,50,3,15,35,80,5);

-- The final creature of Hard has HealthModifier 8 and the one of Nightmare 10 to 13; the videos' health bars agree with
-- both (docs/evidence/i1378h/targets.md). The ambusher is 247333 + index on every difficulty. The crystal point is the second
-- objective's quest_poi_points of the zone's UiMapID (2536, Atal'Aman, lies in Zul'Aman; 2444, Slayer's Rise, in Voidstorm).
-- The trap of a target has no source: estimate, paired by the theme of the trap's and the target's names.
DELETE FROM `prey_hunt_target` WHERE `Difficulty` IN (2,3);
INSERT INTO `prey_hunt_target` (`QuestID`,`Zone`,`Difficulty`,`TargetIndex`,`CrystalX`,`CrystalY`,`CrystalZ`,`CrystalEntry`,`TargetEntry`,`AmbusherEntry`,`TrapEntry`,`Comment`)
SELECT t.`QuestID`, z.`Zone`, t.`Difficulty`, t.`Idx`, pp.`X`, pp.`Y`, pp.`Z`, 249029, t.`TargetEntry`, 247333+t.`Idx`, t.`TrapEntry`,
    LEFT(CONCAT(c.`name`, IF(t.`Difficulty`=2,' (Hard), ',' (Nightmare), '), z.`Comment`), 64)
FROM (
    SELECT 91210 AS `QuestID`,2 AS `Difficulty`,1 AS `Idx`,246438 AS `TargetEntry`,247042 AS `TrapEntry`
    UNION ALL SELECT 91211,3,1,246439,247042
    UNION ALL SELECT 91212,2,2,246925,247042
    UNION ALL SELECT 91213,3,2,246926,247042
    UNION ALL SELECT 91214,2,3,246927,247053
    UNION ALL SELECT 91215,3,3,246928,247053
    UNION ALL SELECT 91216,2,4,246929,247053
    UNION ALL SELECT 91217,3,4,246930,247053
    UNION ALL SELECT 91218,2,5,246932,247070
    UNION ALL SELECT 91219,3,5,246933,247070
    UNION ALL SELECT 91220,2,6,246934,247070
    UNION ALL SELECT 91221,3,6,246935,247070
    UNION ALL SELECT 91222,2,7,246936,247071
    UNION ALL SELECT 91223,3,7,246937,247071
    UNION ALL SELECT 91224,2,8,246938,247080
    UNION ALL SELECT 91225,3,8,246939,247080
    UNION ALL SELECT 91226,2,9,246940,247072
    UNION ALL SELECT 91227,3,9,246941,247072
    UNION ALL SELECT 91228,2,10,246942,247073
    UNION ALL SELECT 91229,3,10,246943,247073
    UNION ALL SELECT 91230,2,11,246944,247073
    UNION ALL SELECT 91231,3,11,246945,247073
    UNION ALL SELECT 91232,2,12,246946,247073
    UNION ALL SELECT 91233,3,12,246947,247073
    UNION ALL SELECT 91234,2,13,246948,247074
    UNION ALL SELECT 91235,3,13,246949,247074
    UNION ALL SELECT 91236,2,14,246950,247074
    UNION ALL SELECT 91237,3,14,246951,247074
    UNION ALL SELECT 91238,2,15,246952,247075
    UNION ALL SELECT 91239,3,15,246953,247075
    UNION ALL SELECT 91240,2,16,246954,247072
    UNION ALL SELECT 91241,3,16,246955,247072
    UNION ALL SELECT 91242,2,17,246956,247076
    UNION ALL SELECT 91256,3,17,246957,247076
    UNION ALL SELECT 91243,2,18,246958,247076
    UNION ALL SELECT 91257,3,18,246959,247076
    UNION ALL SELECT 91244,2,19,246960,247078
    UNION ALL SELECT 91258,3,19,246961,247078
    UNION ALL SELECT 91245,2,20,246963,247078
    UNION ALL SELECT 91259,3,20,246964,247078
    UNION ALL SELECT 91246,2,21,246965,247080
    UNION ALL SELECT 91260,3,21,246966,247080
    UNION ALL SELECT 91247,2,22,246968,247071
    UNION ALL SELECT 91261,3,22,246969,247071
    UNION ALL SELECT 91248,2,23,246972,247079
    UNION ALL SELECT 91262,3,23,246973,247079
    UNION ALL SELECT 91249,2,24,246974,247079
    UNION ALL SELECT 91263,3,24,246975,247079
    UNION ALL SELECT 91250,2,25,246976,247077
    UNION ALL SELECT 91264,3,25,246977,247077
    UNION ALL SELECT 91251,2,26,246978,247077
    UNION ALL SELECT 91265,3,26,246979,247077
    UNION ALL SELECT 91252,2,27,246980,247081
    UNION ALL SELECT 91266,3,27,246981,247081
    UNION ALL SELECT 91253,2,28,246982,247081
    UNION ALL SELECT 91267,3,28,246984,247081
    UNION ALL SELECT 91254,2,29,246985,247082
    UNION ALL SELECT 91268,3,29,246986,247082
    UNION ALL SELECT 91255,2,30,246987,247082
    UNION ALL SELECT 91269,3,30,246988,247082
) t
JOIN `quest_poi` p ON p.`QuestID`=t.`QuestID` AND p.`ObjectiveIndex`=1
JOIN `quest_poi_points` pp ON pp.`QuestID`=p.`QuestID` AND pp.`Idx1`=p.`Idx1` AND pp.`Idx2`=0
JOIN (SELECT 2395 AS `UiMapID`, 1 AS `Zone` UNION ALL SELECT 2437,2 UNION ALL SELECT 2536,2 UNION ALL SELECT 2413,3 UNION ALL SELECT 2405,4 UNION ALL SELECT 2444,4) u ON u.`UiMapID`=p.`UiMapID`
JOIN `prey_hunt_zone` z ON z.`Zone`=u.`Zone`
JOIN `creature_template` c ON c.`entry`=t.`TargetEntry`;
