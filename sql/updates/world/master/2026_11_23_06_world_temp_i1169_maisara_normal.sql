-- TEMP item 1169 staging (reverted before handing back): Maisara Caverns (map 2874) Normal (MapDifficulty 5858) is gated
-- by MapDifficultyXCondition 3844 -> PlayerCondition 142014 (WorldStateExpression 49495 = WSE(48494) == 1 and WorldState
-- 29790 == 0; 48494 = ... or WorldState 29798 == 1). Item 1073's Maisara pulls ran with WorldState 29798 = 1.
DELETE FROM `world_state` WHERE `ID`=29798;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(29798,1,NULL,NULL,'','TEMP item 1169: Maisara Caverns Normal open for staging');
