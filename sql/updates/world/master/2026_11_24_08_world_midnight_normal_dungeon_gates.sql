-- Normal entry gate of each Midnight 5-player dungeon: the Normal MapDifficulty's PlayerCondition carries
-- (WSE 46002 == 1 OR WSE 44171 == 1 OR WorldState <own> == 1) AND WorldState <kill-switch> == 0.
-- WSE 46002 is never true here and WSE 44171 (WorldState 23325) also opens Heroic/Mythic/raids, so each
-- dungeon's own WorldState is set realm-wide (MapIDs NULL) to 1. Each id reaches only that one PlayerCondition.
DELETE FROM `world_state` WHERE `ID` IN (27090,29709,27557,28389,28334,29798,29213,28608,30612);
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(27090,1,NULL,NULL,'','Windrunner Spire (map 2805) - Normal open (PlayerCondition 128895)'),
(29709,1,NULL,NULL,'','Magisters'' Terrace (map 2811) - Normal open (PlayerCondition 145197)'),
(27557,1,NULL,NULL,'','Murder Row (map 2813) - Normal open (PlayerCondition 131843)'),
(28389,1,NULL,NULL,'','Den of Nalorakk (map 2825) - Normal open (PlayerCondition 137589)'),
(28334,1,NULL,NULL,'','The Blinding Vale (map 2859) - Normal open (PlayerCondition 137176)'),
(29798,1,NULL,NULL,'','Maisara Caverns (map 2874) - Normal open (PlayerCondition 142014)'),
(29213,1,NULL,NULL,'','Nexus-Point Xenas (map 2915) - Normal open (PlayerCondition 142603)'),
(28608,1,NULL,NULL,'','Voidscar Arena (map 2923) - Normal open (PlayerCondition 139432)'),
(30612,1,NULL,NULL,'','Altar of Fangs (map 2993) - Normal open (PlayerCondition 151550)');
