-- bot_hazard_spell_area: the cast_line kind (a cast whose spell creates a polygon areatrigger running from the caster
-- toward the cast's target: while the cast is in progress the line is a shape the bots step out of), and its row for
-- The Twin Fangs' Spawn of Vexhul (264023): Corrosive Spit 1291478 (5 s cast) -> areatrigger 42733, 60 x 6 yd, damage 1293295.
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots','cast_line') NOT NULL;
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` = 1291478;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `comment`) VALUES
(1291478, 'cast_line', 1293295, 0, 'The Venomous Abyss, Spawn of Vexhul: Corrosive Spit -> a 60 yd line toward the target (areatrigger 42733)');
