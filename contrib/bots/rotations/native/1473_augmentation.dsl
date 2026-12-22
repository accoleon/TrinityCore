strategy native
spec 1473
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
include _kits/lust.dsl 390386 80000000

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_evoker.dsl

# Item 1033: Zephyr when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 374227
# step 0: 351338 Quell
include _kits/kick.dsl 351338 10
# The controller's dispel order (BotDispelPlan) names Expunge 365585 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 365585
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 363916 363916 60
include _kits/defend_periodic.dsl 363916
# step 1: 363916 Obsidian Scales
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 363916 60
include _kits/defend_hp.dsl 363916 60 35
# Oppressing Roar 372048 with Overawe 374346 (a 30 yd cone ahead of the evoker): it removes an enrage from each enemy in it.
when in_combat and knows(374346) and knows(372048) and ready(372048) and victim and target_dispellable(9) and target_distance <= 25 -> cast 372048 victim
# step 2: 364342 Blessing of the Bronze
# Blessing of the Bronze: the cast 364342 is not an aura; the evoker's own buff is 381748, so the gate reads it
# (the 364342 aura gate never held and recast it on every cooldown).
when knows(364342) and self_level >= 30 and ready(364342) and in_combat and not has_aura(381748) -> cast 364342
# step 3: 409311 Prescience
include _kits/buff.dsl 409311 10
# step 4: 395152 Ebon Might
include _kits/buff.dsl 395152 10
# step 5: 357210 Deep Breath
include _kits/buff.dsl 357210 1
# step 6: 370553 Tip the Scales
include _kits/buff.dsl 370553 10
# step 7: 357208 Fire Breath
include _kits/buff.dsl 357208 1
# step 8: 396286 Upheaval
include _kits/buff.dsl 396286 10
# step 9: 356995 Disintegrate
include _kits/buff.dsl 356995 1
# step 10: 360827 Blistering Scales
include _kits/buff.dsl 360827 10
# step 11: 404977 Time Skip
include _kits/buff.dsl 404977 10
# step 12: 361469 Living Flame
include _kits/buff.dsl 361469 1
