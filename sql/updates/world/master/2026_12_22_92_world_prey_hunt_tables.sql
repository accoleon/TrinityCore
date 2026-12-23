-- Prey hunts: the zones, the targets and the amounts (PreyHuntMgr).

DROP TABLE IF EXISTS `prey_hunt_zone`;
CREATE TABLE `prey_hunt_zone` (
  `Zone` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 141',
  `MapID` int unsigned NOT NULL,
  `AreaID` int unsigned NOT NULL COMMENT 'AreaTable id of the zone',
  `Comment` varchar(64) NOT NULL DEFAULT '',
  PRIMARY KEY (`Zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- UiMapAssignment of the quest_poi UiMapIDs whose PlayerCondition is 141421 (zone 1) to 141424 (zone 4)
INSERT INTO `prey_hunt_zone` (`Zone`,`MapID`,`AreaID`,`Comment`) VALUES
(1,0,15968,'Eversong Woods'),
(2,0,15947,'Zul''Aman'),
(3,2694,15355,'Harandar'),
(4,2771,15458,'Voidstorm');

DROP TABLE IF EXISTS `prey_hunt_target`;
CREATE TABLE `prey_hunt_target` (
  `QuestID` int unsigned NOT NULL,
  `Zone` tinyint unsigned NOT NULL COMMENT 'prey_hunt_zone',
  `Difficulty` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 140: 1 Normal, 2 Hard, 3 Nightmare',
  `TargetIndex` tinyint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 137, world state 28969 + index',
  `CrystalX` float NOT NULL,
  `CrystalY` float NOT NULL,
  `CrystalZ` float NOT NULL,
  `CrystalEntry` int unsigned NOT NULL,
  `TargetEntry` int unsigned NOT NULL COMMENT 'creature of the final fight',
  `AmbusherEntry` int unsigned NOT NULL,
  `TrapEntry` int unsigned NOT NULL,
  `Comment` varchar(64) NOT NULL DEFAULT '',
  PRIMARY KEY (`QuestID`,`Zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- The crystal points are quest_poi_points of the second objective, per zone. The trap of a target has no source: estimate.
INSERT INTO `prey_hunt_target` (`QuestID`,`Zone`,`Difficulty`,`TargetIndex`,`CrystalX`,`CrystalY`,`CrystalZ`,`CrystalEntry`,`TargetEntry`,`AmbusherEntry`,`TrapEntry`,`Comment`) VALUES
(91114,1,1,20,6733,-5055,192,249029,246510,247353,247078,'Consul Nebulor (Normal), Eversong Woods'),
(91119,2,1,25,3087,-7862,147,249029,246516,247358,247077,'Lost Theldrin (Normal), Zul''Aman');

DROP TABLE IF EXISTS `prey_hunt_value`;
CREATE TABLE `prey_hunt_value` (
  `Difficulty` tinyint unsigned NOT NULL,
  `MaxProgress` smallint unsigned NOT NULL COMMENT 'PlayerDataElementCharacter 462; the crystal changes at a third and two thirds of it',
  `RareKill` smallint unsigned NOT NULL,
  `Treasure` smallint unsigned NOT NULL,
  `WorldQuest` smallint unsigned NOT NULL,
  `CoalescingAnguish` smallint unsigned NOT NULL COMMENT 'the summoned Coalesced Anguish killed',
  `TrapDisarmed` smallint unsigned NOT NULL,
  `RemnantOfAnguish` smallint unsigned NOT NULL,
  `AmbushSurvived` smallint unsigned NOT NULL,
  `Riposte` smallint unsigned NOT NULL,
  `AmbushLost` smallint unsigned NOT NULL COMMENT 'taken off when the ambusher kills the hunter',
  `AmbushChance` float NOT NULL COMMENT 'percent per second in combat in the zone',
  `TrapAmbushChance` float NOT NULL COMMENT 'percent per disarmed or sprung trap',
  `TrapDamage` float NOT NULL COMMENT 'percent of maximum health of a sprung trap',
  `DisarmedTrapChance` float NOT NULL COMMENT 'percent per disarmed trap to receive item 255825',
  `ObjectCount` tinyint unsigned NOT NULL COMMENT 'crystals and traps kept near the hunter',
  `ObjectInterval` smallint unsigned NOT NULL COMMENT 'seconds between two of them',
  `ObjectMinDistance` float NOT NULL,
  `ObjectMaxDistance` float NOT NULL,
  `RemnantCurrency` smallint unsigned NOT NULL COMMENT 'currency 3392 per Remnant of Anguish',
  PRIMARY KEY (`Difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Every number is an estimate: no source gives an amount. The measured Nightmare hunt filled its crystal with at least
-- seven progress events, a world quest and one survived ambush among them, in about 4.5 minutes. A Normal hunt needs
-- fewer: five to seven of the events below.
INSERT INTO `prey_hunt_value` (`Difficulty`,`MaxProgress`,`RareKill`,`Treasure`,`WorldQuest`,`CoalescingAnguish`,`TrapDisarmed`,`RemnantOfAnguish`,`AmbushSurvived`,`Riposte`,`AmbushLost`,`AmbushChance`,`TrapAmbushChance`,`TrapDamage`,`DisarmedTrapChance`,`ObjectCount`,`ObjectInterval`,`ObjectMinDistance`,`ObjectMaxDistance`,`RemnantCurrency`) VALUES
(1,100,20,15,34,18,14,8,20,10,10,4,25,10,50,3,15,35,80,5);

-- The Hunt Table's offers: world state 28969 + target index holds 3 * (zone - 1) + difficulty of the target offered.
DELETE FROM `world_state` WHERE `ID` BETWEEN 28970 AND 28999;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`)
WITH RECURSIVE `seq` AS (SELECT 1 AS `i` UNION ALL SELECT `i`+1 FROM `seq` WHERE `i` < 30)
SELECT 28969+`i`, 0, NULL, NULL, '', CONCAT('Prey - Hunt Table offer of target ', `i`) FROM `seq`;
