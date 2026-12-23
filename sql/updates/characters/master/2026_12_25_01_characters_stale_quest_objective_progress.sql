-- Progress saved for objectives the quests no longer have (world 2026_12_26_15_world_skyriding_talents_objectives and
-- 2026_12_26_17_world_stale_quest_objectives): the core reports each one as out of range at every login of its character.
-- Each line keeps the storage indexes its quests still have.
DELETE FROM `character_queststatus_objectives` WHERE
       (`quest` IN (62078))
    OR (`quest` IN (51658, 51667, 56470, 62094, 66112, 77283) AND `objective` NOT IN (0))
    OR (`quest` IN (40593, 60269, 68798) AND `objective` NOT IN (0, 1, 2))
    OR (`quest` IN (41623, 42174) AND `objective` NOT IN (0, 1, 2, 3))
    OR (`quest` IN (36948, 37014) AND `objective` NOT IN (0, 1, 3, 4))
    OR (`quest` IN (59873, 62082) AND `objective` NOT IN (0, 2))
    OR (`quest` IN (37164, 37167) AND `objective` NOT IN (0, 3))
    OR (`quest` IN (38907, 50454, 66684, 74521, 91026, 91031) AND `objective` NOT IN (1))
    OR (`quest` IN (45554) AND `objective` NOT IN (1, 2))
    OR (`quest` IN (25188, 45079) AND `objective` NOT IN (1, 2, 3))
    OR (`quest` IN (75643) AND `objective` NOT IN (2))
    OR (`quest` IN (91009, 91030) AND `objective` NOT IN (3));
DELETE FROM `character_queststatus_objectives_spawn_tracking` WHERE
       (`quest` IN (62078))
    OR (`quest` IN (51658, 51667, 56470, 62094, 66112, 77283) AND `objective` NOT IN (0))
    OR (`quest` IN (40593, 60269, 68798) AND `objective` NOT IN (0, 1, 2))
    OR (`quest` IN (41623, 42174) AND `objective` NOT IN (0, 1, 2, 3))
    OR (`quest` IN (36948, 37014) AND `objective` NOT IN (0, 1, 3, 4))
    OR (`quest` IN (59873, 62082) AND `objective` NOT IN (0, 2))
    OR (`quest` IN (37164, 37167) AND `objective` NOT IN (0, 3))
    OR (`quest` IN (38907, 50454, 66684, 74521, 91026, 91031) AND `objective` NOT IN (1))
    OR (`quest` IN (45554) AND `objective` NOT IN (1, 2))
    OR (`quest` IN (25188, 45079) AND `objective` NOT IN (1, 2, 3))
    OR (`quest` IN (75643) AND `objective` NOT IN (2))
    OR (`quest` IN (91009, 91030) AND `objective` NOT IN (3));
