-- bot_hazard_spell_area: the auras and casts that end in an area spell at a known centre, which the bot hazard scans
-- (BotHazardMgr: dynamic objects, hazard-aura creatures, area triggers, front arcs) cannot see before the area lands.
--   trigger_kind 'aura': an aura on a bot that, when it expires, lands area_spell_id at the bearer. The bearer takes it to
--     a spot more than the area's radius (area_spell_id's SpellInfo) plus a margin from every other party member before
--     the aura's remaining duration runs out (BotAI::UpdateCarriedAreaAvoidance). gather_entry: the creature an expiry
--     leaves behind. With a bot_hazard_creature_reach row for it, the bearer keeps earlier ones and the members out of
--     its reach and, with a bot_hazard_creature_charge row, drops it far from the target it charges; with neither, the
--     bearer drops beside an earlier one when it can.
--   trigger_kind 'cast': a creature cast that, when it completes, lands area_spell_id around the caster. While the cast
--     is in progress the caster is a ground hazard of the area's radius (BotHazardMgr ScanWorld).
--   trigger_kind 'cast_spots': a creature cast that lands area_spell_id at each player's cast-start position (the enum
--     value is added by 2026_12_02_02_characters_bot_hazard_spell_area_cast_spots).
CREATE TABLE IF NOT EXISTS `bot_hazard_spell_area` (
  `trigger_spell_id` int unsigned NOT NULL,
  `trigger_kind` enum('aura','cast','cast_spots') NOT NULL,
  `area_spell_id` int unsigned NOT NULL,
  `gather_entry` int unsigned NOT NULL DEFAULT 0,
  `comment` varchar(160) NOT NULL DEFAULT '',
  PRIMARY KEY (`trigger_spell_id`, `trigger_kind`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Den of Nalorakk, Nalorakk 246404: Echoing Maul 1242860 marks players with 1242869 (4 s); on expiry an Echo of
-- Nalorakk 247301 drops at the bearer and 1242887 (8 yd) lands there. Each Echo casts its own Echoing Maul 1242976
-- (4 s) whenever Nalorakk casts his; on completion 1242887 lands around the Echo.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` IN (1242869, 1242976);
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`,`trigger_kind`,`area_spell_id`,`gather_entry`,`comment`) VALUES
(1242869,'aura',1242887,247301,'Echoing Maul mark (Nalorakk): Echo of Nalorakk + 1242887 at the bearer on expiry'),
(1242976,'cast',1242887,0,'Echoing Maul (Echo of Nalorakk 247301): 1242887 around the Echo on completion');
