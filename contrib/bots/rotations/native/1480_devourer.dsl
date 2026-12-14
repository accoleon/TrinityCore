strategy native
spec 1480
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0
# Devourer casts from range (Consume, Reap, Void Ray and Collapsing Star reach 25 yd). Its soul fragments land beside the
# enemy and a Devourer collects one by walking into it, so a bot that fights in melee walks over them and its Reap, Cull
# and Eradicate gather none (Soulshaper adds each gathered soul's percent to the strike).
posture ranged

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_demon_hunter.dsl

# step 0: 183752 Disrupt
when knows(183752) and self_level >= 19 and ready(183752) and victim and in_combat and interruptible_caster -> cast 183752 victim
# step 1: 198589 Blur
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(198589) and self_level >= 18 and ready(198589) and in_combat and self_deadly and not has_aura(198589) -> cast 198589 self
when knows(198589) and self_level >= 18 and ready(198589) and in_combat and self_hp_pct <= 35 -> cast 198589 self
# step 2: 1217605 Void Metamorphosis
when knows(1217605) and self_level >= 10 and ready(1217605) and in_combat and not own_aura_up(1217605) and not weapon_imbued(1217605) and not poison_class_up(1217605) and not heal_not_needed(1217605) and not dot_still_running(1217605) -> cast 1217605
# Void Metamorphosis: Reaper's Toll while the window Pierce the Veil or Predator's Wake opens (1245523) lasts, then Pierce
# the Veil on every Voidblade charge. The Voidblade button resolves to whichever form override is up; Pierce the Veil's
# charge puts the bot beside its target, where Reaper's Toll's slash reaches.
when knows(1245412) and ready(1245412) and in_combat and victim and has_aura(1245523) -> cast 1245412
when knows(1245412) and ready(1245412) and in_combat and victim and has_aura(1217607) -> cast 1245412
# Void Metamorphosis: Predator's Wake (The Hunt's override in the form) ahead of Void Ray, which is free in the form and
# otherwise takes every free global cooldown: each Collapsing Star resets Predator's Wake, and the reference Devourer casts
# it 1-4 s after every Collapsing Star.
when knows(1246167) and ready(1246167) and in_combat and victim and has_aura(1217607) -> cast 1246167
# step 3: 473728 Void Ray
when knows(473728) and self_level >= 10 and ready(473728) and in_combat and not own_aura_up(473728) and not weapon_imbued(473728) and not poison_class_up(473728) and not heal_not_needed(473728) and not dot_still_running(473728) -> cast 473728
# step 4: 1226019 Reap (Cull in Void Metamorphosis, Eradicate once a full Void Ray upgrades it). Soulshaper adds each
# gathered soul's percent to the strike, so Reap and Cull wait for 4 soul fragments (1245577 counts them; Shattered Souls
# gathers up to 4); Eradicate (1239524) goes at once, as SimulationCraft's Void-Scarred list casts it on the Void Ray cycle.
when knows(1226019) and self_level >= 10 and ready(1226019) and in_combat and (aura_stacks(1245577) >= 4 or has_aura(1239524)) and not own_aura_up(1226019) and not weapon_imbued(1226019) and not poison_class_up(1226019) and not heal_not_needed(1226019) and not dot_still_running(1226019) -> cast 1226019
# step 5: 1246167 The Hunt
when knows(1246167) and self_level >= 48 and ready(1246167) and in_combat and not own_aura_up(1246167) and not weapon_imbued(1246167) and not poison_class_up(1246167) and not heal_not_needed(1246167) and not dot_still_running(1246167) -> cast 1246167
# step 6: 1245412 Voidblade
when knows(1245412) and self_level >= 10 and ready(1245412) and in_combat and not own_aura_up(1245412) and not weapon_imbued(1245412) and not poison_class_up(1245412) and not heal_not_needed(1245412) and not dot_still_running(1245412) -> cast 1245412
# step 7: 258920 Immolation Aura (Soul Immolation 1241937 for the Devourer). In Void Metamorphosis 1217607 it is cast only
# with every charge banked, so the charge Violent Transformation restores on entering the form is spent when the recharge
# would otherwise be lost: retail Devourers on Nek'zali never cast it at form entry (cast 7-23 s later with both charges
# back, or held until the form ends).
when knows(258920) and self_level >= 11 and ready(258920) and in_combat and (not has_aura(1217607) or charges(1241937) >= 2) and not own_aura_up(258920) and not weapon_imbued(258920) and not poison_class_up(258920) and not heal_not_needed(258920) and not dot_still_running(258920) -> cast 258920
# step 8: 473662 Consume
when knows(473662) and self_level >= 10 and ready(473662) and in_combat and not own_aura_up(473662) and not weapon_imbued(473662) and not poison_class_up(473662) and not heal_not_needed(473662) and not dot_still_running(473662) -> cast 473662
