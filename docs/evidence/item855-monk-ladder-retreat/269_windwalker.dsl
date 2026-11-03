strategy native
spec 269
comment compiled SBA ladder + the config's own combat rules
hold_tank_swing 0
out_of_melee_ladder 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `tools/rotation-dsl/compile_dsl.py` to regenerate the SQL rows.

include _shared/recovery.dsl

# step 0: 116705 Spear Hand Strike
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role(tank)` is the same test the deleted switch used.
when in_combat and role(tank) and untaunted_enemy and ready(taunt) -> cast taunt untaunted
when knows(116705) and self_level >= 18 and ready(116705) and victim and in_combat and interruptible_caster -> cast 116705 victim
# step 1: 115203 Fortifying Brew
when knows(115203) and self_level >= 28 and ready(115203) and in_combat and self_hp_pct <= 35 -> cast 115203 self
# Item 855: re-derived from the patch-12.1.5 Windwalker priority (Method, Maxroll, Icy Veins).
# Crackling Jade Lightning is not a rotation rung. Mastery: Combo Strikes - never the same ability
# twice in a row (last_cast_spell_id != id). Chi is power(12), energy power(3).
# Touch of Death
when knows(322109) and self_level >= 10 and ready(322109) and in_combat and last_cast_spell_id != 322109 -> cast 322109
# Strike of the Windlord
when knows(392983) and self_level >= 10 and ready(392983) and in_combat and last_cast_spell_id != 392983 and power(12) >= 2 -> cast 392983
# Whirling Dragon Punch
when knows(152175) and self_level >= 10 and ready(152175) and in_combat and last_cast_spell_id != 152175 -> cast 152175
# Fists of Fury
when knows(113656) and self_level >= 12 and ready(113656) and in_combat and last_cast_spell_id != 113656 and power(12) >= 3 -> cast 113656
# Rising Sun Kick
when knows(107428) and self_level >= 10 and ready(107428) and in_combat and last_cast_spell_id != 107428 and power(12) >= 2 -> cast 107428
# Spinning Crane Kick: 3+ enemies within 8 yd only
when knows(101546) and self_level >= 10 and ready(101546) and in_combat and last_cast_spell_id != 101546 and power(12) >= 2 and enemies_within(8) >= 3 -> cast 101546
# Tiger Palm when under 2 chi or near the energy cap
when knows(100780) and self_level >= 1 and ready(100780) and in_combat and last_cast_spell_id != 100780 and (power(12) < 2 or power_pct(3) >= 80) -> cast 100780
# Blackout Kick
when knows(100784) and self_level >= 2 and ready(100784) and in_combat and last_cast_spell_id != 100784 and power(12) >= 3 -> cast 100784
# Cooldown fillers
when knows(443028) and self_level >= 10 and ready(443028) and in_combat and last_cast_spell_id != 443028 -> cast 443028
when knows(1249625) and self_level >= 10 and ready(1249625) and in_combat and last_cast_spell_id != 1249625 -> cast 1249625
when knows(461404) and self_level >= 10 and ready(461404) and in_combat and last_cast_spell_id != 461404 -> cast 461404
when knows(388193) and self_level >= 10 and ready(388193) and in_combat and last_cast_spell_id != 388193 -> cast 388193
# Filler: Tiger Palm, then Blackout Kick when Tiger Palm was the last cast
when knows(100780) and self_level >= 1 and ready(100780) and in_combat and last_cast_spell_id != 100780 -> cast 100780
when knows(100784) and self_level >= 2 and ready(100784) and in_combat and last_cast_spell_id != 100784 and power(12) >= 3 -> cast 100784
