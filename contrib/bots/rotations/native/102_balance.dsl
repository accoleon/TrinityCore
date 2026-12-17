strategy native
spec 102
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `wrath`): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(190984) and ready(190984) and not is_moving and prepull_opener(190984) -> cast 190984 prepull_target

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_druid.dsl

# step 0: 106839 Skull Bash
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
when in_combat and role == tank and untaunted_enemy and ready(taunt) -> cast taunt untaunted
when knows(106839) and self_level >= 26 and ready(106839) and victim and in_combat and interruptible_caster -> cast 106839 victim
# step 1: 22812 Barkskin
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(22812) and self_level >= 10 and ready(22812) and in_combat and self_deadly and not has_aura(22812) -> cast 22812 self
when knows(22812) and self_level >= 10 and ready(22812) and in_combat and self_hp_pct <= 35 -> cast 22812 self
# step 2: 1126 Mark of the Wild
when knows(1126) and self_level >= 9 and ready(1126) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1126)) and not weapon_imbued(1126) and not poison_class_up(1126) and not heal_not_needed(1126) and not dot_still_running(1126) -> cast 1126
# step 3: 24858 Moonkin Form
when knows(24858) and self_level >= 10 and ready(24858) and in_combat and not own_aura_up(24858) and not weapon_imbued(24858) and not poison_class_up(24858) and not heal_not_needed(24858) and not dot_still_running(24858) -> cast 24858
# Sunfire 93402 and Moonfire 8921 are dummy casts (the DoT auras are 164815 and 164812), so
# dot_still_running never held and Sunfire was recast every GCD. The DoT rules read the aura; Starsurge
# spends Astral Power above the fillers; Wrath and Starfire fill.
# Sunfire is kept on the boss-sized enemy while the bot's own target is an add or the Echo of Jawae: retail's Sunfire ticks
# on Nek'zali for the whole kill (Warcraft Logs Qd8PDF6ZC7MtLWXG#22: 124 ticks over 191 s), and every tick feeds Shooting Stars.
when knows(93402) and ready(93402) and in_combat and boss_missing_my_aura(164815, 5400) -> cast 93402 boss_missing_my_aura(164815, 5400)
when knows(93402) and ready(93402) and in_combat and target_aura_remaining(164815) <= 5400 -> cast 93402
# Moonfire is kept on the boss-sized targets only (victim at least 20 times the druid's health): retail refreshes it
# on Nek'zali and the Echo of Jawae about every 21 s and never on the walking adds.
when knows(8921) and ready(8921) and in_combat and victim_max_hp >= max_hp * 20 and target_aura_remaining(164812) <= 4800 -> cast 8921
when knows(205636) and ready(205636) and in_combat and not own_aura_up(205636) and not weapon_imbued(205636) and not poison_class_up(205636) and not heal_not_needed(205636) and not dot_still_running(205636) -> cast 205636
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
when knows(194223) and ready(194223) and in_combat and not own_aura_up(194223) and not weapon_imbued(194223) and not poison_class_up(194223) and not heal_not_needed(194223) and not dot_still_running(194223) and (not boss_reserve(194223)) -> cast 194223
# Fury of Elune is held for an Eclipse (Lunar 48518 or Solar 48517): the Eclipse's Arcane bonus and Incarnation's
# raise every beam tick, and retail casts every Fury of Elune inside one.
when knows(202770) and ready(202770) and in_combat and (has_aura(48518) or has_aura(48517)) and target_enemies_within(8) >= 1 and not own_aura_up(202770) and not weapon_imbued(202770) and not poison_class_up(202770) and not heal_not_needed(202770) and not dot_still_running(202770) -> cast 202770
# Starfall on two or more enemies: overlapping Starfalls stack, each wave deals its damage once per active Starfall, so
# retail keeps Starfall up on The Twin Fangs (15.7 casts per minute against 1.5 Starsurges)
when knows(191034) and ready(191034) and in_combat and affordable(191034) and target_enemies_within(12) >= 2 -> cast 191034
# The Eclipse button is pressed only when no Eclipse is up: a press during an Eclipse (or Incarnation's) restarts it
# at 15 s and spends a charge, while holding it banks the charge (Improved Eclipse: two) for the next window.
when knows(1233346) and ready(1233346) and in_combat and not has_aura(48518) and not has_aura(48517) and not own_aura_up(1233346) and not weapon_imbued(1233346) and not poison_class_up(1233346) and not heal_not_needed(1233346) and not dot_still_running(1233346) -> cast 1233346
when knows(391528) and ready(391528) and in_combat and not own_aura_up(391528) and not weapon_imbued(391528) and not poison_class_up(391528) and not heal_not_needed(391528) and not dot_still_running(391528) and (not boss_reserve(391528)) -> cast 391528
when knows(88747) and ready(88747) and in_combat and not own_aura_up(88747) and not weapon_imbued(88747) and not poison_class_up(88747) and not heal_not_needed(88747) and not dot_still_running(88747) -> cast 88747
when knows(274281) and ready(274281) and in_combat and not own_aura_up(274281) and not weapon_imbued(274281) and not poison_class_up(274281) and not heal_not_needed(274281) and not dot_still_running(274281) -> cast 274281
# Starweaver: Starweaver's Warp 393942 makes the next Starfall free - it is spent on Starfall ahead of Starsurge
# (the proc is the single-target Starfall's reason to be cast at all).
when knows(191034) and ready(191034) and in_combat and has_aura(393942) -> cast 191034
# Touch the Cosmos 450360 (a free Starsurge or Starfall) is spent on Starfall outside an Eclipse with Meteorites 1240907
# and Aetherial Kindling 327541 (SimulationCraft midnight druid_balance.simc ec_st: starfall,if=variable.starfall_cosmos,
# ahead of Starsurge): the meteorites and the Moonfire/Sunfire extension are worth more than one Starsurge there.
when knows(191034) and ready(191034) and in_combat and has_aura(450360) and knows(1240907) and knows(327541) and not has_aura(48518) and not has_aura(48517) -> cast 191034
when knows(78674) and ready(78674) and in_combat and affordable(78674) -> cast 78674
when knows(194153) and ready(194153) and in_combat and target_enemies_within(8) >= 3 -> cast 194153
# Lunar Calling 429523 (Elune's Chosen): Starfire is the filler on any number of targets.
when knows(429523) and knows(194153) and ready(194153) and in_combat -> cast 194153
when knows(190984) and ready(190984) and in_combat -> cast 190984
when knows(194153) and ready(194153) and in_combat -> cast 194153
