CREATE TABLE IF NOT EXISTS `scene_script_package_member` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `SceneScriptPackageID` int NOT NULL DEFAULT '0',
  `SceneScriptID` int NOT NULL DEFAULT '0',
  `ChildSceneScriptPackageID` int NOT NULL DEFAULT '0',
  `OrderIndex` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
