-- The achievement of the Midnight storyline (42045) completes the campaign's flag quest 90806.
DELETE FROM `achievement_scripts` WHERE `AchievementId` = 42045;
INSERT INTO `achievement_scripts` (`AchievementId`, `ScriptName`) VALUES (42045, 'achievement_midnight');
