CREATE TABLE IF NOT EXISTS `crafting_difficulty` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `MaxRandomSkillBonusPercent` float NOT NULL DEFAULT '0',
  `CraftSkillBonusPercent` float NOT NULL DEFAULT '0',
  `ReCraftSkillBonusPercent` float NOT NULL DEFAULT '0',
  `InspirationSkillBonusPercent` float NOT NULL DEFAULT '0',
  `Field_10_0_0_44649_004` float NOT NULL DEFAULT '0',
  `ConcentrationSkillCurveID` int NOT NULL DEFAULT '0',
  `ConcentrationDifficultyCurveID` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
