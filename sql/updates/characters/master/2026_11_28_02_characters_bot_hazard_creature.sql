-- Creatures the bot hazard layer keeps away from, or stands in the way of, by entry (BotHazardMgr LoadCreatureRows).
--   bot_hazard_creature_reach: a creature that strikes the nearest player within `reach` yd. Every party bot keeps
--     more than the reach (plus both combat reaches and the escape clearance) from it (BotHazard ScanWorld: a ground
--     hazard centred on the creature); `still_only` 1: only while the creature is not moving; `from_centre` 1: `reach`
--     runs from the creature's centre, its own combat reach not added.
--   bot_hazard_creature_charge: a creature that, while its summoner carries `summoner_aura_id`, runs at the nearest
--     `target_entry`; it stops on the first player within `intercept_range` yd of it, else at `target_reach` yd of the
--     target. The party's non-tank bots stand on the paths, one per charging creature, nearest the target first
--     (BotAI::UpdateChargeBlock). prepare_power_pct > 0: once the summoner's power reaches it (the charge comes at
--     its full power), the still creatures count as runners already, so the blockers are on the paths when it starts.
DROP TABLE IF EXISTS `bot_hazard_creature_reach`;
CREATE TABLE `bot_hazard_creature_reach` (
  `entry` int unsigned NOT NULL,
  `reach` float NOT NULL,
  `still_only` tinyint unsigned NOT NULL DEFAULT 0,
  `from_centre` tinyint unsigned NOT NULL DEFAULT 0,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DROP TABLE IF EXISTS `bot_hazard_creature_charge`;
CREATE TABLE `bot_hazard_creature_charge` (
  `entry` int unsigned NOT NULL,
  `target_entry` int unsigned NOT NULL,
  `summoner_aura_id` int unsigned NOT NULL DEFAULT 0,
  `intercept_range` float NOT NULL,
  `target_reach` float NOT NULL,
  `prepare_power_pct` tinyint unsigned NOT NULL DEFAULT 0,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Den of Nalorakk, Echo of Nalorakk 247301. The reach is the script's (npc_nalorakk_echo ECHO_SLASH_CENTRE_YD: Spectral
-- Slash 1255577 on a player whose centre comes within 3 yd of the Echo's from 2.1 s after it stops): the client data names no radius for it
-- (1255570's area trigger 39748 has no AreaTrigger row and no areatrigger_create_properties row). The charge is
-- Fury of the War God 1243002 on Nalorakk 246404, the Echo's summoner, sending it at Zul'jarra 246409: Echoing Fury
-- 1243408 on the first player within ECHO_INTERCEPT_RANGE 3.5 yd, Demoralizing Scream 1262253 at ECHO_REACH_RANGE 4 yd.
INSERT INTO `bot_hazard_creature_reach` (`entry`,`reach`,`still_only`,`from_centre`,`comment`) VALUES
(247301,1.5,1,1,'Echo of Nalorakk: Spectral Slash 1255577 on a player whose centre is within 3 yd of its own while stopped (npc_nalorakk_echo ECHO_SLASH_CENTRE_YD): 1.5 yd and the player''s combat reach 1.5');
-- Den of Nalorakk, Sentinel of Winter 244100: the Raging Squall tornado (244696) hits a player within 4 yd, centre to centre, as it wanders
-- (npc_sentinel_raging_squall); every party bot keeps out of that reach. `from_centre` 1: the reach runs from the
-- tornado's centre, so it is 2.5 yd and the player's combat reach 1.5.
INSERT INTO `bot_hazard_creature_reach` (`entry`,`reach`,`still_only`,`from_centre`,`comment`) VALUES
(244696,2.5,0,1,'Raging Squall (Sentinel of Winter 1235623): 1235641 on a player within 4 yd of its centre while it wanders: 2.5 yd and the player''s combat reach 1.5');
DELETE FROM `bot_hazard_creature_charge` WHERE `entry` = 247301;
-- Nalorakk casts Fury of the War God at 100 energy and gains 4 a second (boss_nalorakk_loa_of_war ENERGY_PER_SECOND):
-- 80 is 5 s ahead, the walk from the arena to the Echoes' converging paths near Zul'jarra.
INSERT INTO `bot_hazard_creature_charge` (`entry`,`target_entry`,`summoner_aura_id`,`intercept_range`,`target_reach`,`prepare_power_pct`,`comment`) VALUES
(247301,246409,1243002,3.5,4,80,'Echo of Nalorakk charges Zul''jarra during Fury of the War God 1243002 (at 100 energy): Echoing Fury 1243408 within 3.5 yd, Demoralizing Scream 1262253 at 4 yd (npc_nalorakk_echo)');
