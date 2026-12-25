strategy native
spec 255
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_hunter.dsl

# out of combat: 982 Revive Pet when no living pet is out (2.5 s cast, 35 focus; in combat the shots spend the focus first, so the pet stayed dead). With no dead pet the core refuses it SPELL_FAILED_BAD_TARGETS and 883 below calls the living one
when knows(982) and not in_combat and not is_moving and not movement_is_mounted and not has_pet and ready(982) -> cast 982
# out of combat: 883 Call Pet 1 when no living pet is out
when knows(883) and not in_combat and not movement_is_mounted and not has_pet and ready(883) -> cast 883
# out of combat: 136 Mend Pet on a hurt pet before the next pull
when knows(136) and not in_combat and has_pet and pet_hp_pct <= 80 and not find_pet_aura(136) and ready(136) -> cast 136

# step 0: 147362 Counter Shot
include _kits/kick.dsl 147362 18
# step 1: 109304 Exhilaration
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 264735 264735 60
include _kits/defend_periodic.dsl 109304
include _kits/defend_deadly.dsl 109304 10
include _kits/defend_hp.dsl 109304 10 45
# Tranquilizing Shot 19801 on an enraged enemy: it removes the enrage.
include _kits/soothe_enrage.dsl 19801
# 136 Mend Pet on the pet at half health in combat
when knows(136) and in_combat and has_pet and pet_hp_pct <= 50 and not find_pet_aura(136) and ready(136) -> cast 136
# step 2: 982 Revive Pet
when knows(982) and self_level >= 10 and ready(982) and in_combat and not has_pet and not own_aura_up(982) and not weapon_imbued(982) and not poison_class_up(982) and not heal_not_needed(982) and not dot_still_running(982) -> cast 982
# step 3: 883 Call Pet 1
when knows(883) and self_level >= 10 and ready(883) and in_combat and not has_pet and not own_aura_up(883) and not weapon_imbued(883) and not poison_class_up(883) and not heal_not_needed(883) and not dot_still_running(883) -> cast 883
# step 4: 1250646 Takedown
include _kits/buff.dsl 1250646 10
# step 5: 259489 Kill Command
include _kits/buff.dsl 259489 11
# step 6: 1261193 Boomstick
include _kits/buff.dsl 1261193 10
# step 7: 1251592 Flamefang Pitch
include _kits/buff.dsl 1251592 10
# step 8: 259495 Wildfire Bomb
include _kits/buff.dsl 259495 20
# step 9: 186270 Raptor Strike
include _kits/buff.dsl 186270 10
# step 10: 185358 Arcane Shot
include _kits/buff.dsl 185358 10
# step 11: 56641 Steady Shot
include _kits/buff.dsl 56641 10
