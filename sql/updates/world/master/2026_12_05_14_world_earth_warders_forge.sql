-- Forging A New Future (quest 66056) in the Obsidian Citadel forge, The Waking Shores: the world data spawns
-- neither its Earth-Warder's Forge (gameobject 377013, spellcaster: spell 383893 -> 383894 kill credit 194540,
-- objective 1) nor its Cindershard Coal (gameobject 377012, chest with chestPersonalLoot 110902, objective 2,
-- item 192548), and the coal's loot has no rows.
-- Points: wowhead's map points (UiMap 2022 percent -> world through UiMapAssignment 66185), z the forge floor
-- the surface probe reads at each (the WMO floor at 207.4; the last coal stands on the terrain outside).
-- The forge's display box extends 30 yd along its local -X from its origin: the orientation turns that side toward
-- the guide's point (24.63, 60.88), so the forge covers it.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99470114 AND 99470119;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470114,377013,2444,0,0,'0',0,0,0,-1,2143.17,2708.83,207.41,1.09,0,0,0.518515,0.855068,300,255,1,'',NULL,0),
(99470115,377012,2444,0,0,'0',0,0,0,-1,2169.78,2708.83,207.41,0,0,0,0,1,300,255,1,'',NULL,0),
(99470116,377012,2444,0,0,'0',0,0,0,-1,2164.46,2676.90,207.35,0,0,0,0,1,300,255,1,'',NULL,0),
(99470117,377012,2444,0,0,'0',0,0,0,-1,2100.61,2676.90,207.39,0,0,0,0,1,300,255,1,'',NULL,0),
(99470118,377012,2444,0,0,'0',0,0,0,-1,2105.93,2660.94,207.37,0,0,0,0,1,300,255,1,'',NULL,0),
(99470119,377012,2444,0,0,'0',0,0,0,-1,2148.50,2605.07,201.99,0,0,0,0,1,300,255,1,'',NULL,0);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=110902 AND `Item`=192548;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(110902,0,192548,100,1,1,0,1,2,'Cindershard Coal');
