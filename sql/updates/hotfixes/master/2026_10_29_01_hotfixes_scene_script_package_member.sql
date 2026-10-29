-- SceneScriptPackageMember.db2 store (HOTFIX_SEL_SCENE_SCRIPT_PACKAGE_MEMBER): the table the hotfix select reads.
-- Empty; the base DB2 file carries the data. Resolves a scene package to its SceneScript records (bot scene triggers).

CREATE TABLE IF NOT EXISTS `scene_script_package_member` (
    `ID`                        INT UNSIGNED NOT NULL DEFAULT '0',
    `SceneScriptPackageID`      INT NOT NULL DEFAULT '0',
    `SceneScriptID`             INT NOT NULL DEFAULT '0',
    `ChildSceneScriptPackageID` INT NOT NULL DEFAULT '0',
    `OrderIndex`                INT NOT NULL DEFAULT '0',
    `VerifiedBuild`             INT NOT NULL DEFAULT '0',
    PRIMARY KEY (`ID`, `VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
