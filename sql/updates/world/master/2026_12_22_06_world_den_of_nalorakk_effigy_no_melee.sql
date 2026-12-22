-- Starvation Effigy 245567 (summoned by Spirit of Hunger 245855, Den of Nalorakk) only casts: CREATURE_STATIC_FLAG_NO_MELEE_FLEE
-- (0x00100000), which Creature::CanMelee reads. In stored Mythic Keystone logs none swings at anyone. It is sessile, so it flees nowhere.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00100000 WHERE `Entry` = 245567;
