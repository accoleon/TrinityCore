strategy native
spec 267
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_warlock.dsl
#
# Conjured items (roadmap item 668, 471 Phase 4a): inside a rest, with no healthstone in the bags,
# create one - 6201 casts 23517 (Healthstone 5512), which the in-combat healthstone rule uses. Only
# inside a rest (user 2026-10-27): the rest holds the bot still for the 3 s cast.
include _kits/rest_healthstone.dsl 6201
#
# Soulwell (roadmap item 869, 471 Phase 4b): at an LFG run's first gather, before the first pull,
# create a Soulwell - 29893 (L47) places GO 303148 (party only), whose use-spell 34130 gives the
# member a Healthstone 5512; the dungeon manager has each member take one. `first_gather` turns
# false once this bot has placed its object for the run, so the well goes down once per run.
include _kits/gather_self.dsl 29893

# out of combat: 691 Summon Felhunter in a party (a tank, or a group in an instance) (pet_is_summon_of: the pet is already a felhunter)
when knows(691) and self_level >= 23 and not in_combat and not is_moving and not movement_is_mounted and ready(691) and not has_aura(196099) and (group_tank or (is_in_instance and group_members >= 2)) and not pet_is_summon_of(691) -> cast 691
# out of combat: 688 Summon Imp in a party (a tank, or a group in an instance: group_tank is a living tank only) below Felhunter's level (the Voidwalker's taunt and area Consuming Shadows pull creatures off the tank)
when knows(688) and not (knows(691) and self_level >= 23) and not in_combat and not is_moving and not movement_is_mounted and ready(688) and not has_aura(196099) and (group_tank or (is_in_instance and group_members >= 2)) and not pet_is_summon_of(688) -> cast 688
# out of combat: 697 Summon Voidwalker out of a party (pet_is_summon_of: the pet is already a voidwalker)
when knows(697) and self_level >= 10 and not in_combat and not is_moving and not movement_is_mounted and ready(697) and not has_aura(196099) and not (group_tank or (is_in_instance and group_members >= 2)) and not pet_is_summon_of(697) -> cast 697

# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 104773 104773 60
include _kits/defend_periodic.dsl 104773
# step 0: 104773 Unending Resolve
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 104773 4
include _kits/defend_hp.dsl 104773 4 35
# step 3: 108503 Grimoire of Sacrifice
when knows(108503) and self_level >= 10 and ready(108503) and in_combat and has_pet and not has_aura(196099) -> cast 108503
# Corruption 172 resolves to Wither 445468, whose DoT aura is 445474 (Corruption's is 146739): the
# refresh gate reads whichever aura is on the target. Immolate 348 (its DoT is 157736) resolves to Wither too, and
# reads both. Chaos Bolt and Conflagrate spend before the filler;
# Incinerate is the filler.
include _kits/buff_nolevel.dsl 152108
when knows(172) and ready(172) and in_combat and target_aura_remaining(445474) <= 5400 and target_aura_remaining(146739) <= 5400 -> cast 172
when knows(348) and ready(348) and in_combat and affordable(348) and target_aura_remaining(157736) <= 4500 and target_aura_remaining(445474) <= 4500 -> cast 348
include _kits/buff_nolevel.dsl 1122
include _kits/buff_nolevel.dsl 442726
when knows(5740) and ready(5740) and in_combat and affordable(5740) and target_enemies_within(8) >= 3 and not has_aura(5740) -> cast 5740
when knows(1214467) and ready(1214467) and in_combat and affordable(1214467) and target_enemies_within(8) >= 3 and not has_aura(1214467) -> cast 1214467
include _kits/buff_nolevel.dsl 196447
when knows(17962) and ready(17962) and in_combat -> cast 17962
when knows(116858) and ready(116858) and in_combat and affordable(116858) -> cast 116858
when knows(17877) and ready(17877) and in_combat and affordable(17877) and target_hp_pct <= 20 -> cast 17877
when knows(6353) and ready(6353) and in_combat and affordable(6353) -> cast 6353
when knows(29722) and ready(29722) and in_combat -> cast 29722
when knows(686) and ready(686) and in_combat and not knows(29722) -> cast 686
