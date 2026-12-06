-- Return to Roscha (66006) needs Shikaar Supplies (376534) in Khasar's cave; the guide steps after it click
-- a Mysterious Paw Print (379321, Mysterious Beast 70185) and River Reeds (376152, Connection to Ohn'ahra 65805).
-- None had a spawn. Positions and rotations are the LoreWalker rows, spawned in phase 0.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99470172 AND 99470179;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470172,376534,2444,0,0,'0',0,0,0,-1,-200.818,495.26,352.682,5.45517,0,0,-0.402283,0.915515,7200,255,1,'',NULL,0),
(99470173,379321,2444,0,0,'0',0,0,0,-1,-183.656,1110.11,366.552,2.1211,0,0,-0.872623,-0.488394,300,255,1,'',NULL,0),
(99470174,376152,2444,0,0,'0',0,0,0,-1,-419.953,1493.98,337.65,3.78044,0,0,-0.949417,0.314019,300,255,1,'',NULL,0),
(99470175,376152,2444,0,0,'0',0,0,0,-1,-459.65,1513.65,337.762,2.21357,0,0,-0.894265,-0.447539,300,255,1,'',NULL,0),
(99470176,376152,2444,0,0,'0',0,0,0,-1,-506.852,1482.58,337.538,3.81029,0,0,-0.944625,0.328152,300,255,1,'',NULL,0),
(99470177,376152,2444,0,0,'0',0,0,0,-1,-525.739,1499.26,337.106,2.00544,0,0,-0.842937,-0.538012,300,255,1,'',NULL,0),
(99470178,376152,2444,0,0,'0',0,0,0,-1,-544.267,1509.78,337.89,2.65339,0,0,-0.970355,-0.241683,300,255,1,'',NULL,0),
(99470179,376152,2444,0,0,'0',0,0,0,-1,-581.632,1488.87,337.587,3.09479,0,0,-0.999726,-0.0234015,300,255,1,'',NULL,0);
