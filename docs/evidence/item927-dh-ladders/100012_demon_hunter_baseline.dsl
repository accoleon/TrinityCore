strategy native
spec 100012
comment Demon Hunter before a specialization (levels 8-9): Chaos Strike on the victim whenever fury allows
hold_tank_swing 0
out_of_melee_ladder 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `tools/rotation-dsl/compile_dsl.py` to regenerate the SQL rows.
#
# A Demon Hunter starts at level 8 with one combat attack, Chaos Strike (344862, 40 fury; the
# engine casts Annihilation 201427 in its place while Metamorphosis applies). Fury comes from its
# auto-attacks, so the rung waits on the spell's cost instead of being refused NO_POWER.
# Every rung is gated on `knows(id)`: the core grants the spells by level, the ladder never does.

include _shared/recovery.dsl

when in_combat and role(tank) and untaunted_enemy and ready(taunt) -> cast taunt untaunted
# Chaos Strike: melee, 40 fury.
when knows(344862) and ready(344862) and victim and in_combat and target_distance <= 5 and self_power >= 40 -> cast 344862 victim
