-- The Venomous Abyss (map 3004): the Soulcoilers wing's trash packs aggro as a group (creature_formations, groupAI 3 =
-- FLAG_MEMBERS_ASSIST_MEMBER: any member engaged engages the rest; the packs stand still, so dist/angle are 0).
-- Packs: the retail video's sections (docs/reference/venomous-abyss-normal-clear.json, entry corridor P01-P03 and the
-- walk to the Pit of Fangs P06/P12) matched to the spawns of 2026_12_03_09_world_the_venomous_abyss_spawns.sql.
-- 99401728-99401729 2 Venomfang Juggernaut (x 61, the entrance pair)
-- 99401730-99401735 4 Venomfang Assassin + 2 Venomfang Seer (x 107-112)
-- 99401736-99401739 4 Venomfang Juggernaut (x 160-174, before Nek'zali)
-- 99401741-99401744 2 Venomfang Juggernaut + 2 Venomfang Seer (x 292-299)
-- 99401746-99401748 2 Venomfang Juggernaut + 1 Venomfang Assassin (x 364-369)
-- 99401749-99401750 2 Venomfang Juggernaut (x 379-391, y -68)

DELETE FROM `creature_formations` WHERE `memberGUID` IN (99401728, 99401729, 99401730, 99401731, 99401732, 99401733, 99401734, 99401735, 99401736, 99401737, 99401738, 99401739, 99401741, 99401742, 99401743, 99401744, 99401746, 99401747, 99401748, 99401749, 99401750);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(99401728, 99401728, 0, 0, 3),
(99401728, 99401729, 0, 0, 3),
(99401733, 99401730, 0, 0, 3),
(99401733, 99401731, 0, 0, 3),
(99401733, 99401732, 0, 0, 3),
(99401733, 99401733, 0, 0, 3),
(99401733, 99401734, 0, 0, 3),
(99401733, 99401735, 0, 0, 3),
(99401736, 99401736, 0, 0, 3),
(99401736, 99401737, 0, 0, 3),
(99401736, 99401738, 0, 0, 3),
(99401736, 99401739, 0, 0, 3),
(99401741, 99401741, 0, 0, 3),
(99401741, 99401742, 0, 0, 3),
(99401741, 99401743, 0, 0, 3),
(99401741, 99401744, 0, 0, 3),
(99401746, 99401746, 0, 0, 3),
(99401746, 99401747, 0, 0, 3),
(99401746, 99401748, 0, 0, 3),
(99401749, 99401749, 0, 0, 3),
(99401749, 99401750, 0, 0, 3);
