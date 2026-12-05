-- Drainage Solutions (70994), The Waking Shores: Zikkori 196820 starts the quest and, on retail, ends it; the ender
-- relation was missing, so the completed quest could not be turned in.
DELETE FROM `creature_questender` WHERE `id`=196820 AND `quest`=70994;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES
(196820,70994,0);
