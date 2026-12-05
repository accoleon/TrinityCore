-- Hornswoggled! 66830 and Home Is Where the Frogs Are 66831 (The Waking Shores): Keshki 191011 takes the frogs back,
-- Keshki 190868 (the frogs' home) ends the follow-up. Neither quest had an ender, so neither could be turned in.
DELETE FROM `creature_questender` WHERE (`id`=191011 AND `quest`=66830) OR (`id`=190868 AND `quest`=66831);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(191011, 66830, 0),
(190868, 66831, 0);
