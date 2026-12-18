# i1889a: unused rotation DSL gates deleted

Branch `slice/i1889a`, base `bots` 6744adb2ad, change b42ccab641.

Deleted (no .dsl under contrib/bots/rotations, no bot_encounter_tactic row - its `conditions` column is the `not_slowed` bit
only, its `target` column names tactic targets - no SQL under sql/, no compiler fixture, no C++ outside the gate table used
the DSL name): gates alive_attackers, attacker_max_hp, walking_add_grip_target, assigned_kick, assigned_kick_target,
assigned_group_cooldown, target_deadly, target_deadly_by_ability; element fields max_mana, mana_pct, duration_ms,
attacking_me, level_diff; sets alive_attackers, target_auras. With them: enum entries, evaluator cases, TARGET_TABLE rows,
Set::AliveAttackers/TargetAuras, ElementFact::AttackingMe/LevelDiff (+ BotTargetMgr evaluator), dsl_vocab.py and dslcheck.py
names, README lines.
Kept (C++ outside the table still calls them): BotEncounter::WalkingAddGripTarget (Grip tactic), AssignedKickCaster (kick
orders), AssignedGroupCooldown (gate assigned_group_cooldown_spell), TimelineGate (deadly, deadly_by_ability).

Rotation leg: den.stage x 12 copies per build on one slice, rebuilt between arms (run_id 3 changed, copies a-l; run_id 4
base, copies m-x). Every party finished, 3 bosses, 0 deaths. `rotation-welch.tsv`: casts/min within +-2.2 %, |Welch t| <= 0.92.
