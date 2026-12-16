-- The Twin Fangs (Vexhul 257361, Ithraz 257368): CREATURE_STATIC_FLAG_FLOATING (0x20000000) disables gravity at spawn/reset.
-- The spawns stand at z 464.553 over the venom pool, whose floor is 444.761; with gravity the client drops each twin to the floor
-- and only its frills show above the venom. Without gravity the client keeps the spawn height and the twins stand risen.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x20000000 WHERE `Entry` IN (257361, 257368);
