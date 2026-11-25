-- TEMP item 1219 staging (reverted before handing back): Den of Nalorakk Normal gate (WorldState 28389).
DELETE FROM `world_state` WHERE `ID`=28389;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(28389,1,NULL,NULL,'','TEMP item 1219: Den of Nalorakk Normal open for staging');
