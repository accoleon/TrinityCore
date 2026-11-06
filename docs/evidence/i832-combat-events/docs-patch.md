# docs/bot-events.md and docs/structured-log-design.md edits (root-repo files; a slice does not edit them)

structured-log-design.md, Combat row: replace `death.died / revived / corpse_run` with `death.died / revived`; add `spacing.step_aside` / `back_off`.

bot-events.md 'Events written' rows to add (all `Combat.*`, Bot() set, span ids where a quest State exists):
- rotation.engage: entry, guid, name, started_by (bot: the bot's own EngageTarget/ChaseForEngage stamped a unit of this fight within the 10 s before it opened; attacked otherwise), distance, bot_hp, target_hp. A fight that opens and kills the bot between two updates still writes engage then fight_end result=died.
- rotation.fight_end: ms, kills, result (won/died/retreat/evade), hp_from, hp_to, entry
- rotation.cast_unverified: spell, target_entry, site, why, hp_from, hp_to, read_ms, deferrals
- retreat.start: step, hp, floor_pct, ttd_s, ttk_s, losing, attackers, distance, new_hostiles, retreat_no, attackers_text
- retreat.end: ended_by (recovered/budget/died/logout), ms, hp, recover_pct, attackers, in_combat. A retreat still open at death closes with ended_by=died before death.died; at logout with ended_by=logout (ms only).
- spacing.step_aside: phase (start/end), other_entry, other_guid, apart_yd, n (end row)
- spacing.back_off: other_entry, other_guid, distance, min_yd, max_yd, bearing, mob_orientation, absolute, relative
- rest.start: rest_id, seg, step, hp, mana, line_pct, opened_by (gm/ready_gate/mana_line/health_line)
- rest.end: rest_id, seg, ms, hp_from, hp_to, mana_from, mana_to, line_pct, recuperate, exit, reason, aura_end, opened_by (the rest.start opener: gm/ready_gate/mana_line/health_line), combat_by (who opened the fight that ended the window, reason=combat: bot or the attacker; - otherwise), held_for, food, drink
- death.died: cause (creature/player: a killer; environmental: no killer and an environmental damage tick within 2 s; self: no killer otherwise; unknown: no Unit::Kill seen), env_type (EnviromentalDamage 0 exhausted, 1 drowning, 2 fall, 3 lava, 4 slime, 5 fire; environmental only, else 0), killer_entry, killer_guid, killer_name, killer_level (GetLevelForTarget(bot): the level the bot fights), killer_raw_level (GetLevel()), killer_max_hp (all 0/empty without a creature/player killer), bot_max_hp, map, x, y, z, instance - read in Unit::Kill, where the core decides the death - then attackers, hp_before, mana_before, guide, step, quest_id, dungeon_map
- death.environmental: one row per environmental damage tick (Player::EnvironmentalDamage; Bot.EventLog.Level >= 1, the store's only on-level): env_type, damage, hp (percent before the tick), in_water, under_water, map, x, y, z, motion (current movement generator type); env_type=3 adds liquid_status, liquid_level, liquid_type, liquid_flags
- death.revived: how (in_place/offset/dungeon_entrance/resurrected_by_player), dead_ms, offset_yd, step, deaths_at_step
- spec.spec_set: from, to, from_name, to_name, why (roster/player_choice/lfg_role/gm), by, + role/class_counts
- spec.talent: spec, ranks (0 in selection mode), level, mode
