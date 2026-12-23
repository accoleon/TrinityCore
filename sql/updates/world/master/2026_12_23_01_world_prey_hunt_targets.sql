-- Prey hunts: the thirty Normal targets in all four zones (prey_hunt_target).
-- Quest 91094 + target index; the ambusher is 247333 + index. The crystal point is the second objective's
-- quest_poi_points of the zone's UiMapID (2536, Atal'Aman, lies inside Zul'Aman).
-- The trap of a target has no source: estimate, paired by the theme of the trap's and the target's names.
DELETE FROM `prey_hunt_target` WHERE `Difficulty`=1;
INSERT INTO `prey_hunt_target` (`QuestID`,`Zone`,`Difficulty`,`TargetIndex`,`CrystalX`,`CrystalY`,`CrystalZ`,`CrystalEntry`,`TargetEntry`,`AmbusherEntry`,`TrapEntry`,`Comment`)
SELECT p.`QuestID`, z.`Zone`, 1, t.`Idx`, pp.`X`, pp.`Y`, pp.`Z`, 249029, t.`TargetEntry`, 247333+t.`Idx`, t.`TrapEntry`,
    LEFT(CONCAT(c.`name`,' (Normal), ',z.`Comment`), 64)
FROM (
    SELECT 1 AS `Idx`,246434 AS `TargetEntry`,247042 AS `TrapEntry`
    UNION ALL SELECT 2,246491,247042
    UNION ALL SELECT 3,246492,247053
    UNION ALL SELECT 4,246493,247053
    UNION ALL SELECT 5,246494,247070
    UNION ALL SELECT 6,246495,247070
    UNION ALL SELECT 7,246496,247071
    UNION ALL SELECT 8,246498,247080
    UNION ALL SELECT 9,246499,247072
    UNION ALL SELECT 10,246500,247073
    UNION ALL SELECT 11,246501,247073
    UNION ALL SELECT 12,246502,247073
    UNION ALL SELECT 13,246503,247074
    UNION ALL SELECT 14,246504,247074
    UNION ALL SELECT 15,246505,247075
    UNION ALL SELECT 16,246506,247072
    UNION ALL SELECT 17,246507,247076
    UNION ALL SELECT 18,246508,247076
    UNION ALL SELECT 19,246509,247078
    UNION ALL SELECT 20,246510,247078
    UNION ALL SELECT 21,246511,247080
    UNION ALL SELECT 22,246512,247071
    UNION ALL SELECT 23,246514,247079
    UNION ALL SELECT 24,246515,247079
    UNION ALL SELECT 25,246516,247077
    UNION ALL SELECT 26,246517,247077
    UNION ALL SELECT 27,246518,247081
    UNION ALL SELECT 28,246519,247081
    UNION ALL SELECT 29,246520,247082
    UNION ALL SELECT 30,246521,247082
) t
JOIN `quest_poi` p ON p.`QuestID`=91094+t.`Idx` AND p.`ObjectiveIndex`=1
JOIN `quest_poi_points` pp ON pp.`QuestID`=p.`QuestID` AND pp.`Idx1`=p.`Idx1` AND pp.`Idx2`=0
JOIN (SELECT 2395 AS `UiMapID`, 1 AS `Zone` UNION ALL SELECT 2437,2 UNION ALL SELECT 2536,2 UNION ALL SELECT 2413,3 UNION ALL SELECT 2405,4) u ON u.`UiMapID`=p.`UiMapID`
JOIN `prey_hunt_zone` z ON z.`Zone`=u.`Zone`
JOIN `creature_template` c ON c.`entry`=t.`TargetEntry`;

-- Crystal points that fail on the server's terrain, moved (estimates): 91103 and 91117 (Zul'Aman) are in water; the
-- ground of 91121 (Harandar) lies 12 yd under its point; no path reaches the points of 91111 and 91109 (Harandar), moved 21 and 47 yd.
UPDATE `prey_hunt_target` SET `CrystalX`=6539, `CrystalY`=-6271, `CrystalZ`=336.6 WHERE `QuestID`=91103 AND `Zone`=2;
UPDATE `prey_hunt_target` SET `CrystalX`=4471, `CrystalY`=-8095, `CrystalZ`=-1.2 WHERE `QuestID`=91117 AND `Zone`=2;
UPDATE `prey_hunt_target` SET `CrystalZ`=1215.4 WHERE `QuestID`=91121 AND `Zone`=3;
UPDATE `prey_hunt_target` SET `CrystalX`=231, `CrystalY`=758, `CrystalZ`=1160.5 WHERE `QuestID`=91111 AND `Zone`=3;
UPDATE `prey_hunt_target` SET `CrystalX`=77, `CrystalY`=-744, `CrystalZ`=1043.5 WHERE `QuestID`=91109 AND `Zone`=3;
