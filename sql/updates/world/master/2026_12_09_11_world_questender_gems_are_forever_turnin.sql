-- The quest giver the guide turns the quest in at is also its ender; the
-- other ender is only visible while the preceding quest is in progress.
DELETE FROM `creature_questender` WHERE `id` = 223924 AND `quest` = 82467;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(223924, 82467, 0);
