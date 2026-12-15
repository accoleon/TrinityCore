-- bot_hazard_spell_area: the cast_line kind (a cast whose spell creates a polygon areatrigger running from the caster
-- toward the cast's target: while the cast is in progress the line is a shape the bots step out of). Its rows of The
-- Twin Fangs are the `hazard` lines of dungeon_guides/the-venomous-abyss.guide, written by the guide's encounter migration.
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots','cast_line') NOT NULL;
