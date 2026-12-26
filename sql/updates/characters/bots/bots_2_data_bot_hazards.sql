-- The areas and creatures the bots' hazard layer reads from no spell data (BotHazardMgr). The rows a dungeon guide gives are in the
-- compiled encounter file.
-- bot_hazard_spell_area: a spell whose area the client data does not show. trigger_kind: `aura` leaves the area at its bearer,
-- `cast` at the caster, `cast_spots` where each member stood when the cast began, `cast_line` toward the target, `cast_members` at
-- some of the players when the cast ends, `ground_hold` is ground that keeps pushes off whoever stands in it and hurts nobody.
-- area_yd: the radius when the area spell carries none, or that of a cast_spots strike by_centre. by_centre: it strikes by the player's centre, the combat reach not added.
-- launch_ms: how long after the cast its missile is launched.
-- bot_hazard_creature_reach: a creature that strikes the nearest player within `reach` yd. still_only: only while it does not move;
-- from_centre: the reach runs from its centre.
-- bot_hazard_creature_charge: a creature that, while its summoner carries `summoner_aura_id`, runs at the nearest `target_entry` and
-- stops on the first player within `intercept_range` yd. From prepare_power_pct of the summoner's power on, the blockers take their
-- places. hit_spell_id: what the player it stops on takes.

DELETE FROM `bot_hazard_creature_charge` WHERE `entry`=247301;
INSERT INTO `bot_hazard_creature_charge` (`entry`, `target_entry`, `summoner_aura_id`, `intercept_range`, `target_reach`, `prepare_power_pct`, `hit_spell_id`, `comment`) VALUES
(247301, 246409, 1243002, 3.5, 4, 80, 1243408, 'Echo of Nalorakk charges Zul\'jarra during Fury of the War God 1243002 (at 100 energy): Echoing Fury 1243408 within 3.5 yd, Demoralizing Scream 1262253 at 4 yd (npc_nalorakk_echo)');

DELETE FROM `bot_hazard_creature_reach` WHERE `entry` IN (190699, 244696, 247301);
INSERT INTO `bot_hazard_creature_reach` (`entry`, `reach`, `still_only`, `from_centre`, `comment`) VALUES
(190699, 3.5, 1, 1, 'Lava Pool of Ral\'kala: Fire Barrage 1287796 on a player whose centre is within 5 yd of its own (npc_ralkala LavaRange): 3.5 yd and the player\'s combat reach 1.5'),
(244696, 2.5, 0, 1, 'Raging Squall (Sentinel of Winter 1235623): 1235641 on a player whose centre is within 2.5 yd of its own: 1 yd and the player\'s combat reach 1.5, and 1.5 yd for its next steps as it wanders'),
(247301, 1.5, 1, 1, 'Echo of Nalorakk: Spectral Slash 1255577 on a player whose centre is within 3 yd of its own while stopped (npc_nalorakk_echo ECHO_SLASH_CENTRE_YD): 1.5 yd and the player\'s combat reach 1.5');

DELETE FROM `bot_hazard_spell_area` WHERE (`trigger_spell_id`, `trigger_kind`) IN ((1234314, 'ground_hold'), (1239860, 'aura'), (1240280, 'cast'), (1242869, 'aura'), (1242976, 'cast'), (1246986, 'cast_spots'), (1266178, 'ground_hold'), (1285425, 'aura'), (1285453, 'aura'), (1287434, 'aura'), (1296722, 'cast_members'));
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `area_yd`, `by_centre`, `launch_ms`, `comment`) VALUES
(1234314, 'ground_hold', 1235841, 0, 0, 0, 0, 'Snowdrift (Fractured Shivercore 244759, The Sentinel of Winter): holds against the storm of Frozen Tempest 1235656'),
(1239860, 'aura', 1239871, 0, 4, 1, 0, 'Den of Nalorakk, Glacial Revenant: Cryo Surge -> 1239871 round the bearer every second, by the player\'s centre'),
(1240280, 'cast', 1240280, 0, 0, 0, 0, 'Den of Nalorakk, Avatar of Determination: Pulverize, 12 yd around the Avatar on completion'),
(1242869, 'aura', 1242887, 247301, 0, 1, 0, 'Echoing Maul mark (Nalorakk): Echo of Nalorakk + 1242887 at the bearer on expiry'),
(1242976, 'cast', 1242887, 0, 0, 1, 0, 'Echoing Maul (Echo of Nalorakk 247301): 1242887 around the Echo on completion'),
(1246986, 'cast_spots', 1247030, 0, 4, 1, 500, 'Poison Spear Volley (Grizzled Warbringer 245146): 1247030 at each player\'s cast-start position, on whose centre is within 4 yd'),
(1266178, 'ground_hold', 1266193, 0, 0, 0, 0, 'Snowdrift (Glacial Revenant 241876): the same ground, 20 s'),
(1285425, 'aura', 1285616, 0, 8, 0, 0, 'The Venomous Abyss, Sszorak: Raging Crosswinds -> 1285616 around the bearer on expiry'),
(1285453, 'aura', 1285616, 0, 8, 0, 0, 'The Venomous Abyss, Sszorak: Raging Crosswinds (pair) -> 1285616 around the bearer on expiry'),
(1287434, 'aura', 1292899, 0, 0, 0, 0, 'The Venomous Abyss, Nek\'zali: Essence Rend -> Latent Cultist (1292899 and areatrigger 42081) at the bearer on expiry'),
(1296722, 'cast_members', 1247366, 0, 0, 0, 0, 'Earthquake (Loa Speaker Nanea 244889): 1247366 at two random players where they stand at the end of the cast');
