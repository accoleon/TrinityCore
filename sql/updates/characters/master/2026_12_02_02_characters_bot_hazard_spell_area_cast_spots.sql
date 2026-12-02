-- bot_hazard_spell_area trigger_kind 'cast_spots': a creature cast that, when it completes, lands area_spell_id at each
-- player's position on the caster's threat list (within 100 yd) when the cast began. From the first scan that sees the
-- cast until shortly after it ends, each of those positions is a ground hazard of the area's radius (BotHazardMgr
-- ScanWorld), so a bot steps off its own spot and off every other member's.
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots') NOT NULL;

-- Den of Nalorakk, Grizzled Warbringer 245146: Poison Spear Volley 1246986 (2 s cast); its rider 245148 throws a spear
-- (missile 1247028, lands 0.5 s after launch) at each player's cast-start position, and 1247030 (4 yd) lands there.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` = 1246986;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`,`trigger_kind`,`area_spell_id`,`gather_entry`,`comment`) VALUES
(1246986,'cast_spots',1247030,0,'Poison Spear Volley (Grizzled Warbringer 245146): 1247030 at each player''s cast-start position');
