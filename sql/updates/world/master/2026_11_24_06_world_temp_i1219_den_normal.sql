-- TEMP item 1219 staging (reverted before handing back): Den of Nalorakk (map 2825) Normal (MapDifficulty 5633) is gated
-- by MapDifficultyXCondition 3718 -> PlayerCondition 137589 "This dungeon is not currently available on Normal difficulty."
-- (WorldStateExpression 49510 = WSE(46868) == 1 and WorldState 29812 == 0; 46868 = WSE(46002) == 1 or WSE(44171) == 1
-- or WorldState 28389 == 1), the same gate item 1172 records for Maisara Caverns.
DELETE FROM `world_state` WHERE `ID`=28389;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(28389,1,NULL,NULL,'','TEMP item 1219: Den of Nalorakk Normal open for staging');
