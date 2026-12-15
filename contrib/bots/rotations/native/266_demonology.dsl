strategy native
spec 266
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_warlock.dsl
#
# Conjured items (roadmap item 668, 471 Phase 4a): inside a rest, with no healthstone in the bags,
# create one - 6201 casts 23517 (Healthstone 5512), which the in-combat healthstone rule uses. Only
# inside a rest (user 2026-10-27): the rest holds the bot still for the 3 s cast.
when not in_combat and not is_moving and resting and enemies_within(15) == 0 and carries(healthstone) == 0 and knows(6201) and ready(6201) -> cast 6201 self
#
# Soulwell (roadmap item 869, 471 Phase 4b): at an LFG run's first gather, before the first pull,
# create a Soulwell - 29893 (L47) places GO 303148 (party only), whose use-spell 34130 gives the
# member a Healthstone 5512; the dungeon manager has each member take one. `first_gather` turns
# false once this bot has placed its object for the run, so the well goes down once per run.
when first_gather and not in_combat and not is_moving and enemies_within(15) == 0 and knows(29893) and ready(29893) -> cast 29893 self

# out of combat: 30146 Summon Felguard (pet_is_summon_of: the pet is already a felguard)
when knows(30146) and self_level >= 10 and not in_combat and not is_moving and not movement_is_mounted and ready(30146) and not pet_is_summon_of(30146) -> cast 30146
# out of combat, before the Summon Felguard talent: 688 Summon Imp in a party (a tank, or a group in an instance)
when not knows(30146) and knows(688) and not in_combat and not is_moving and not movement_is_mounted and ready(688) and (group_tank or (is_in_instance and group_members >= 2)) and not pet_is_summon_of(688) -> cast 688
# out of combat, before the Summon Felguard talent: 697 Summon Voidwalker out of a party
when not knows(30146) and knows(697) and self_level >= 10 and not in_combat and not is_moving and not movement_is_mounted and ready(697) and not (group_tank or (is_in_instance and group_members >= 2)) and not pet_is_summon_of(697) -> cast 697

# step 0: 104773 Unending Resolve
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(104773) and self_level >= 4 and ready(104773) and in_combat and self_deadly and not has_aura(104773) -> cast 104773 self
when knows(104773) and self_level >= 4 and ready(104773) and in_combat and self_hp_pct <= 35 -> cast 104773 self
# Combat order: SimulationCraft midnight warlock_demonology.simc (soulharvest list) - power_siphon at 1 Demonic Core or fewer >
# call_dreadstalkers > summon_demonic_tyrant > implosion > hand_of_guldan > demonbolt with a Demonic Core under 4 Soul Shards > shadow_bolt.
# Soul Shards are power 7 at 10 per shard (max 50).
# step 10: 264130 Power Siphon - sacrifices up to 2 Wild Imps for 2 Demonic Core 264173 (refused without a Wild Imp)
when knows(264130) and ready(264130) and in_combat and aura_stacks(264173) <= 1 -> cast 264130
# Dominion of Argus 1276166 (after the Demonic Tyrant): Hand of Gul'dan first while it is up - every second cast summons a demon
# from Argus and each refunds a Soul Shard (SimulationCraft midnight diabolist hand_of_guldan,if=buff.dominion_of_argus.up).
# Hand of Gul'dan costs 3 Soul Shards (SpellPower 4987: 30).
when knows(105174) and ready(105174) and in_combat and has_aura(1276166) and power(7) >= 30 -> cast 105174
# step 4: 264119 Summon Vilefiend
when knows(264119) and self_level >= 10 and ready(264119) and in_combat and not own_aura_up(264119) and not weapon_imbued(264119) and not poison_class_up(264119) and not heal_not_needed(264119) and not dot_still_running(264119) -> cast 264119
# step 5: 104316 Call Dreadstalkers
when knows(104316) and self_level >= 10 and ready(104316) and in_combat and not own_aura_up(104316) and not weapon_imbued(104316) and not poison_class_up(104316) and not heal_not_needed(104316) and not dot_still_running(104316) -> cast 104316
# step 8: 265187 Summon Demonic Tyrant - at 5 Soul Shards, so Dominion of Argus opens with Hand of Gul'dan casts banked
# (SimulationCraft midnight diabolist summon_demonic_tyrant,if=soul_shard=5), or once it has waited 8 s for them
when knows(265187) and self_level >= 10 and ready(265187) and in_combat and (power(7) >= 50 or ready_ms(265187) > 8000) and not own_aura_up(265187) and not weapon_imbued(265187) and not poison_class_up(265187) and not heal_not_needed(265187) and not dot_still_running(265187) -> cast 265187
# Diabolist: Infernal Bolt 433891 turns Shadow Bolt 686 into Infernal Bolt 434506 (3 Soul Shards) and Ruination 433885 turns Hand of
# Gul'dan 105174 into Ruination 434635 (no Soul Shard); both are cast as soon as they are up (SimulationCraft midnight
# diabolist lines infernal_bolt and ruination ahead of hand_of_guldan)
when knows(105174) and ready(105174) and victim and in_combat and has_aura(433885) -> cast 105174 victim
when knows(686) and ready(686) and victim and in_combat and has_aura(433891) and power(7) < 30 -> cast 686 victim
# 196277 Implosion with To Hell and Back 1281511, which turns each 2 imploded imps into an empowered one, or on 3 or more
# enemies (SimulationCraft midnight implosion line). SimulationCraft waits for 6 Wild Imps (Hand of Gul'dan's 55659 and
# To Hell and Back's 143622); the bot's fewer Hand of Gul'dan casts keep fewer imps up, so it implodes at 4 (two
# empowered imps).
when knows(196277) and ready(196277) and victim and in_combat and own_summon_count(55659) + own_summon_count(143622) >= 4 and (knows(1281511) or enemies_within(40) >= 3) -> cast 196277 victim
# step 6: 105174 Hand of Gul'dan - costs 3 Soul Shards (power 7, 10 per shard); at 5 Soul Shards, or at 3 and more when the
# Demonic Tyrant is more than 5 s away (SimulationCraft midnight diabolist hand_of_guldan,if=soul_shard>=3&cooldown.summon_demonic_tyrant.remains>5|soul_shard=5)
when knows(105174) and self_level >= 10 and ready(105174) and in_combat and power(7) >= 30 and (power(7) >= 50 or not knows(265187) or cd_remaining(265187) > 5000) and not own_aura_up(105174) and not weapon_imbued(105174) and not poison_class_up(105174) and not heal_not_needed(105174) and not dot_still_running(105174) -> cast 105174
# step 9: 264178 Demonbolt - only with a Demonic Core 264173 (instant, spends a stack) and under 4 Soul Shards (it gives 2)
when knows(264178) and ready(264178) and victim and in_combat and has_aura(264173) and power(7) < 40 -> cast 264178 victim
# step 7: 686 Shadow Bolt - the filler, last
when knows(686) and self_level >= 1 and ready(686) and in_combat and not own_aura_up(686) and not weapon_imbued(686) and not poison_class_up(686) and not heal_not_needed(686) and not dot_still_running(686) -> cast 686
