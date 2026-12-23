-- DamageModifier = reference unmitigated melee swing at +2 / our raw swing at DamageModifier 1 (the derivation script
-- under docs/evidence; reference report Rq8vjW6TXLaMwYPA +24, level multiplier ratio 6.52, Fortified 1.20 trash / Tyrannical 1.15 boss).
-- The values apply to Mythic (23) and Mythic Keystone (8) only: own creature_template_difficulty rows copied from the DifficultyID 0 row;
-- Normal/Heroic keep the 0 row (DamageModifier restored to 1). ContentTuningID = 0 on the new rows: Creature::ApplyLevelScaling then takes the
-- map difficulty's tuning (Creature.cpp: 'if (!contentTuningId && !IsCritter())' -> mapDifficulty->ContentTuningID), the tuning a creature without
-- its own row already gets from the map difficulty (map 2825: Mythic 3025, Mythic Keystone 1279), so level and health are unchanged.
-- BaseAttackTime = the reference swing interval (creature_template, all difficulties; procs per minute depend on it): The Hoardmonger 1000 ms,
-- the rest 2000 ms (0; every melee swing is a cast event in the reference, dodged and parried ones included). Their Mythic/Keystone DamageModifier is the per-swing ratio at that interval
-- (the swing scales with BaseAttackTime), ratio at 2000 ms x 2000 / BaseAttackTime. Normal/Heroic keep DamageModifier 1.
-- entry | creature | DamageModifier | source
-- 241808 | Territorial Matriarch | 1.71 | own
-- 241809 | Curious Yearling | 1.43 | own
-- 241812 | The Hoardmonger | 12.10 | own
-- 241813 | Thornclaw Gatherer | 2.67 | own
-- 241814 | Earthwhisper Tender | 2.73 | own
-- 241816 | Keen-Eyed Striker | 2.69 | own
-- 241869 | Avatar of Determination | 6.52 | own
-- 241872 | Frigid Mauler | 3.63 | own
-- 241874 | Frostfang | 1.81 | own
-- 241876 | Glacial Revenant | 2.77 | own
-- 241911 | Terra Rumbler | 2.73 | own
-- 244100 | Sentinel of Winter | 6.34 | own
-- 244889 | Loa Speaker Nanea | 2.68 | family
-- 245139 | Stormbound Mystic | 2.28 | own
-- 245143 | Ruthless Totemcaller | 1.42 | own
-- 245145 | Bonded Beasttamer | 2.68 | family
-- 245146 | Grizzled Warbringer | 3.08 | own
-- 245190 | Loyal Saberfang | 2.49 | own
-- 245752 | Keen-Eyed Striker | 2.69 | own
-- 245855 | Spirit of Hunger | 4.63 | own
-- 246404 | Nalorakk | 7.43 | own
-- restore the DifficultyID 0 rows; BaseAttackTime is the reference swing interval (attack speed is the same on every difficulty)

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI', `CreatureImmunitiesId`=-172 WHERE `entry`=241869;
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-172, `ScriptName`='boss_sentinel_of_winter' WHERE `entry`=244100;

UPDATE `creature_template_difficulty` SET `LootID`=241808, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=241808 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=241809, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=241809 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=241813, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=241813 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=241814, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=241814 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=241816, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=241816 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `LootID`=241869, `GoldMin`=2500, `GoldMax`=5000, `StaticFlags1`=268435456 WHERE `Entry`=241869 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `LootID`=241872, `GoldMin`=2500, `GoldMax`=5000, `StaticFlags1`=268435456 WHERE `Entry`=241872 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `LootID`=241874, `GoldMin`=2500, `GoldMax`=5000, `StaticFlags1`=268435456 WHERE `Entry`=241874 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `LootID`=241876, `GoldMin`=2500, `GoldMax`=5000, `StaticFlags1`=268435456 WHERE `Entry`=241876 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906, `LootID`=241911, `GoldMin`=2500, `GoldMax`=5000, `StaticFlags1`=268435456 WHERE `Entry`=241911 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=244100 WHERE `Entry`=244100 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=245139, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=245139 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=245146, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=245146 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=245190, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=245190 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=245855, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=245855 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=246404 WHERE `Entry`=246404 AND `DifficultyID`=0;
