-- 84424 'Forward, to Adventure!' has no ender; the portals' kill credit completes it and Chromie (167032) takes it.

DELETE FROM `creature_questender` WHERE `id`=167032 AND `quest`=84424;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(167032, 84424);
