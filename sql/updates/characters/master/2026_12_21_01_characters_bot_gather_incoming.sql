-- The gather capacity lane's incoming damage per creature entry and key level (BotGatherCapacity): the damage one living
-- creature of the entry deals the party's tank and the other members a second while it fights the party (after armor,
-- before absorbs). Seed rows carry the reference Warcraft Logs fight they were read from (`source` = 'wcl:CODE#FIGHT',
-- read by the seed reader in the run's evidence); the server writes the rows it learns as `source` = 'learned' (the seed is the
-- prior of their blend). `weight_s` is the creature-seconds behind the row (the blend's weight).
CREATE TABLE IF NOT EXISTS `bot_gather_incoming` (
  `entry` int unsigned NOT NULL,
  `key_level` tinyint unsigned NOT NULL,
  `source` varchar(32) NOT NULL,
  `tank_dps` double NOT NULL DEFAULT 0,
  `other_dps` double NOT NULL DEFAULT 0,
  `weight_s` double NOT NULL DEFAULT 0,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`entry`, `key_level`, `source`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Rq8vjW6TXLaMwYPA#1 +24: per source entry, damage a creature-second (tank, the other players), creature-seconds
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241813,24,87965,17949,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Thornclaw Gatherer, 1795 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241812,24,311647,310558,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- The Hoardmonger, 237 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241808,24,165629,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Territorial Matriarch, 853 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (246404,24,192633,240211,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Nalorakk, 222 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241911,24,100943,154286,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Terra Rumbler, 337 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241874,24,72013,1395,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Frostfang, 1165 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241816,24,78086,104253,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Keen-Eyed Striker, 433 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241872,24,95172,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Frigid Mauler, 807 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (244100,24,203537,132512,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Sentinel of Winter, 223 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245146,24,178794,180103,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Grizzled Warbringer, 186 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245145,24,117140,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Bonded Beasttamer, 473 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241869,24,199463,74598,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Avatar of Determination, 152 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245855,24,163490,153689,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Spirit of Hunger, 110 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245143,24,172222,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Ruthless Totemcaller, 170 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241814,24,49563,1203,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Earthwhisper Tender, 532 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241876,24,99283,60603,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Glacial Revenant, 160 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245190,24,92960,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Loyal Saberfang, 245 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (241809,24,37504,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Curious Yearling, 528 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (272074,24,151262,494027,26,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Volatile Totem, 26 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (250478,24,104463,341486,33,'wcl:Rq8vjW6TXLaMwYPA#1'); -- The Winter Squall, 33 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245148,24,74666,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Grizzled Warbringer, 175 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (244889,24,27954,66142,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Loa Speaker Nanea, 107 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (248666,24,15031,73094,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Magma Totem, 101 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245139,24,28319,0,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Stormbound Mystic, 225 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (244759,24,6162,7530,60,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Fractured Shivercore, 116 creature-s
REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES (245567,24,0,0,37,'wcl:Rq8vjW6TXLaMwYPA#1'); -- Starvation Effigy, 37 creature-s
