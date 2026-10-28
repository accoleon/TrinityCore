-- Gilneas City (map 654, Worgen starter): vehicle ids, horse spellclicks and the quest phase progression.
-- Source: LoA-Pandaria-Playerbots v1.0.4 release world.sql (MoP 5.4.8). Every spell's phase was checked
-- against this client's SpellEffect (aura 261 PHASE, MiscValue2 = phase id); both VehicleIds exist in its
-- Vehicle DB2.

-- 35905 King Greymane's Horse (14293 Save Krennan Aranas) and 35231 Crowley's Horse (14212 Sacrifices).
UPDATE `creature_template` SET `VehicleId` = 494 WHERE `entry` = 35905;
UPDATE `creature_template` SET `VehicleId` = 463 WHERE `entry` = 35231;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (35905, 35231);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(35905, 63151, 1, 0),
(35231, 46598, 1, 0);

-- Phase progression after 14159, zone 4714 (Gilneas) and its parent area 4755 (Gilneas City).
-- quest_start_status 64 = rewarded; quest_end_status 11 = none|complete|incomplete (aura held until the
-- end quest is rewarded). flags 3 = autocast, as on the existing Gilneas rows.
--   72870 -> phase 171 (14159..14293)   72872 -> 172 (14293..14221)   76642 -> 179 (14221..14222)
--   68481 -> 181 (14375..14386)         68483 -> 183 (14386..14466)   69484 -> 186 (14466..24676)
--   69485 -> 187 (24676..24904)         70696 -> 190 (24904..24902)   69486 -> 188 (24902..24679)
--   70695 -> 189 (24679..24681)         74093 -> 191 (24681..)
DELETE FROM `spell_area` WHERE `area` IN (4714, 4755)
  AND `spell` IN (72870, 72872, 76642, 68481, 68483, 69484, 69485, 70696, 69486, 70695, 74093);
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(72870, 4714, 14159, 14293, 0, 0, 2, 3, 64, 11), (72870, 4755, 14159, 14293, 0, 0, 2, 3, 64, 11),
(72872, 4714, 14293, 14221, 0, 0, 2, 3, 64, 11), (72872, 4755, 14293, 14221, 0, 0, 2, 3, 64, 11),
(76642, 4714, 14221, 14222, 0, 0, 2, 3, 64, 11), (76642, 4755, 14221, 14222, 0, 0, 2, 3, 64, 11),
(68481, 4714, 14375, 14386, 0, 0, 2, 3, 64, 11), (68481, 4755, 14375, 14386, 0, 0, 2, 3, 64, 11),
(68483, 4714, 14386, 14466, 0, 0, 2, 3, 64, 11), (68483, 4755, 14386, 14466, 0, 0, 2, 3, 64, 11),
(69484, 4714, 14466, 24676, 0, 0, 2, 3, 64, 11), (69484, 4755, 14466, 24676, 0, 0, 2, 3, 64, 11),
(69485, 4714, 24676, 24904, 0, 0, 2, 3, 64, 11), (69485, 4755, 24676, 24904, 0, 0, 2, 3, 64, 11),
(70696, 4714, 24904, 24902, 0, 0, 2, 3, 64, 11), (70696, 4755, 24904, 24902, 0, 0, 2, 3, 64, 11),
(69486, 4714, 24902, 24679, 0, 0, 2, 3, 64, 11), (69486, 4755, 24902, 24679, 0, 0, 2, 3, 64, 11),
(70695, 4714, 24679, 24681, 0, 0, 2, 3, 64, 11), (70695, 4755, 24679, 24681, 0, 0, 2, 3, 64, 11),
(74093, 4714, 24681, 0,     0, 0, 2, 3, 64, 11), (74093, 4755, 24681, 0,     0, 0, 2, 3, 64, 11);

-- 49416 Generic Quest Invisibility Detection 1: the source holds it from 14159 to 14222 (three rows,
-- split at 14293 and 14221). The existing 4756 row (14078..14099) stays: it is the Merchant Square leg.
-- The source's 14078..14159 zone-wide 49416 and 59073 rows are not taken: the existing 59073 rows
-- (4756 from 14078, 4714/4755/4757 from 14099 complete|rewarded) already phase 170 and match upstream.
-- The existing 68630 row on 4786 (always..14375) is a superset of the source's 14222..14375 and stays.
DELETE FROM `spell_area` WHERE `spell` = 49416 AND `area` IN (4714, 4755);
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(49416, 4714, 14159, 14293, 0, 0, 2, 3, 64, 11), (49416, 4755, 14159, 14293, 0, 0, 2, 3, 64, 11),
(49416, 4714, 14293, 14221, 0, 0, 2, 3, 64, 11), (49416, 4755, 14293, 14221, 0, 0, 2, 3, 64, 11),
(49416, 4714, 14221, 14222, 0, 0, 2, 3, 64, 11), (49416, 4755, 14221, 14222, 0, 0, 2, 3, 64, 11);
