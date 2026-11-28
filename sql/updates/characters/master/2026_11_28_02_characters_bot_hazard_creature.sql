-- Creatures the bot hazard layer keeps away from, or stands in the way of, by entry (BotHazardMgr LoadCreatureRows).
--   bot_hazard_creature_reach: a creature that strikes the nearest player within `reach` yd. Every party bot keeps
--     more than the reach (plus both combat reaches and the escape clearance) from it (BotHazard ScanWorld: a ground
--     hazard centred on the creature); `still_only` 1: only while the creature is not moving.
--   bot_hazard_creature_charge: a creature that, while its summoner carries `summoner_aura_id`, runs at the nearest
--     `target_entry`; it stops on the first player within `intercept_range` yd of it, else at `target_reach` yd of the
--     target. The party's non-tank bots stand on the paths, one per charging creature, nearest the target first
--     (BotAI::UpdateChargeBlock).
CREATE TABLE IF NOT EXISTS `bot_hazard_creature_reach` (
  `entry` int unsigned NOT NULL,
  `reach` float NOT NULL,
  `still_only` tinyint unsigned NOT NULL DEFAULT 0,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `bot_hazard_creature_charge` (
  `entry` int unsigned NOT NULL,
  `target_entry` int unsigned NOT NULL,
  `summoner_aura_id` int unsigned NOT NULL DEFAULT 0,
  `intercept_range` float NOT NULL,
  `target_reach` float NOT NULL,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Den of Nalorakk, Echo of Nalorakk 247301. The reach is the script's (npc_nalorakk_echo ECHO_SLASH_RANGE 10 yd: Spectral
-- Slash 1255577 on the nearest player 8 s after the Echo stops, then every 12 s): the client data names no radius for it
-- (1255570's area trigger 39748 has no AreaTrigger row and no areatrigger_create_properties row). The charge is
-- Fury of the War God 1243002 on Nalorakk 246404, the Echo's summoner, sending it at Zul'jarra 246409: Echoing Fury
-- 1243408 on the first player within ECHO_INTERCEPT_RANGE 3.5 yd, Demoralizing Scream 1262253 at ECHO_REACH_RANGE 4 yd.
DELETE FROM `bot_hazard_creature_reach` WHERE `entry` = 247301;
INSERT INTO `bot_hazard_creature_reach` (`entry`,`reach`,`still_only`,`comment`) VALUES
(247301,10,1,'Echo of Nalorakk: Spectral Slash 1255577 on the nearest player within 10 yd while stopped (npc_nalorakk_echo ECHO_SLASH_RANGE)');
DELETE FROM `bot_hazard_creature_charge` WHERE `entry` = 247301;
INSERT INTO `bot_hazard_creature_charge` (`entry`,`target_entry`,`summoner_aura_id`,`intercept_range`,`target_reach`,`comment`) VALUES
(247301,246409,1243002,3.5,4,'Echo of Nalorakk charges Zul''jarra during Fury of the War God 1243002: Echoing Fury 1243408 within 3.5 yd, Demoralizing Scream 1262253 at 4 yd (npc_nalorakk_echo)');
