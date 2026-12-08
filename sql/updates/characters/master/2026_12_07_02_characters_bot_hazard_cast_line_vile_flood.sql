-- bot_hazard_spell_area: The Twin Fangs' Vexhul, Vile Flood 1294293 (4 s cast) -> areatrigger 42841 from its areatrigger aura,
-- a 45 yd wedge (26 yd half width at its end) toward the cast's target, damage 1294605: while the cast is in progress the
-- wedge is a front shape the bots step out of.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` = 1294293;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `comment`) VALUES
(1294293, 'cast_line', 1294605, 0, 'The Venomous Abyss, Vexhul: Vile Flood -> a 45 yd wedge toward the target (areatrigger 42841)');
