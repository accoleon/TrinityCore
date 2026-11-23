-- TEMP item 1117 staging (reverted before handing back; item 1118's TEMP migration): Maisara Caverns (map 2874) Normal is
-- gated by PlayerCondition 142014 (WorldState 29798 == 1).
DELETE FROM `world_state` WHERE `ID`=29798;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(29798,1,NULL,NULL,'','TEMP item 1117: Maisara Caverns Normal open for staging');
