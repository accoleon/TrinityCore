strategy native
spec 63
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `pyroblast`): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(11366) and ready(11366) and not is_moving and prepull_opener(11366) -> cast 11366 prepull_target

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
when knows(80353) and ready(80353) and in_combat and lust_caster and not boss_reserve(80353) and victim and victim_max_hp >= 80000000 and not (has_aura(57724) or has_aura(57723) or has_aura(80354) or has_aura(390435) or has_aura(264689) or has_aura(95809)) -> cast 80353

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_mage.dsl
#
# Conjured items (roadmap item 668, 471 Phase 4a): inside a rest, with no food or drink in the bags,
# conjure some - 190336 casts 116136 solo (Conjured Mana Pudding 80610, food and drink at once) and
# the recovery rules above then use it. Only inside a rest (user 2026-10-27): the rest holds the bot
# still for the 3 s cast.
when not in_combat and not is_moving and resting and enemies_within(15) == 0 and (carries(food) == 0 or carries(drink) == 0) and knows(190336) and ready(190336) -> cast 190336 self
#
# Party table (roadmap item 869, 471 Phase 4b): at an LFG run's first gather, before the first pull,
# place the Refreshment Table - in a group 190336 casts 167145 (GO 233282, 50 charges, party only),
# and the dungeon manager has each member take its Conjured Mana Bun 113509 from it. `first_gather`
# turns false once this bot has placed its object for the run, so the table goes down once per run.
when first_gather and not in_combat and not is_moving and enemies_within(15) == 0 and knows(190336) and ready(190336) -> cast 190336 self

# step 0: 2139 Counterspell
when knows(2139) and self_level >= 7 and ready(2139) and victim and in_combat and interruptible_caster -> cast 2139 victim
# step 1: 45438 Ice Block
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(45438) and self_level >= 10 and ready(45438) and in_combat and self_deadly and not has_aura(45438) -> cast 45438 self
when knows(45438) and self_level >= 10 and ready(45438) and in_combat and self_hp_pct <= 25 -> cast 45438 self
# step 2: 1459 Arcane Intellect
when knows(1459) and self_level >= 8 and ready(1459) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1459)) and not weapon_imbued(1459) and not poison_class_up(1459) and not heal_not_needed(1459) and not dot_still_running(1459) -> cast 1459
# Item 1317: pack rows - Blazing Barrier, Frost Nova (not with a living group tank) and Arcane Explosion when melee enemies reach the bot.
when knows(235313) and ready(235313) and in_combat and not has_aura(235313) and (melee_attackers_within(8) >= 1 or attackers >= 2 or self_hp_pct <= 80) -> cast 235313 self
when knows(122) and ready(122) and in_combat and not (group_tank and group_tank_hp > 0) and (melee_attackers_within(8) >= 2 or (melee_attackers_within(8) >= 1 and self_hp_pct <= 60)) -> cast 122 self
when knows(1449) and ready(1449) and in_combat and melee_attackers_within(10) >= 3 and self_mana_pct >= 15 -> cast 1449 self
# The Fire priority follows SimulationCraft midnight ActionPriorityLists/default/mage_fire.simc (the
# sf_combustion, sf_filler and fireblast lists). Pyroblast and Flamestrike are cast on Hot Streak! 48108 (instant)
# or Pyroclasm 269651 only; neither is a hard-cast filler. Flamestrike replaces Pyroblast only at 3+ enemies
# around the target and only with Fuel the Fire 416094 talented (`variable.sf_filler_flamestrike` is
# 3 + 999 * !talent.fuel_the_fire). Fireball is the filler; Fire Blast turns Heating Up 48107 into Hot Streak!.
# The engine starts no rule while the bot casts, so Fire Blast fires between casts instead of `use_while_casting`.
# Combustion on cooldown in a boss fight (`boss_fight`); outside an instance also at a boss-size target or a pack. Inside a
# dungeon or raid it is held for the next boss while its pull comes within the cooldown (`boss_reserve`), so a raid boss
# pull opens with it instead of finding it spent on the trash before the pull.
when knows(190319) and self_level >= 29 and ready(190319) and in_combat and victim and not has_aura(190319) and (boss_fight or (is_in_instance and not boss_reserve(190319)) or (not is_in_instance and (victim_max_hp >= 5000000 or target_enemies_within(8) >= 3))) -> cast 190319
# Meteor inside Combustion, or on cooldown when Combustion is more than 30 s away.
when knows(153561) and ready(153561) and in_combat and victim and (has_aura(190319) or not knows(190319) or cd_remaining(190319) > 30000) -> cast 153561
# Hot Streak! (and Hyperthermia 383874): Flamestrike at 3+ enemies with Fuel the Fire, else Pyroblast.
when knows(1254851) and knows(416094) and in_combat and victim and (has_aura(48108) or has_aura(383874)) and target_enemies_within(8) >= 3 -> cast 1254851
when knows(2120) and not knows(1254851) and knows(416094) and in_combat and victim and (has_aura(48108) or has_aura(383874)) and target_enemies_within(8) >= 3 -> cast 2120
when knows(11366) and ready(11366) and in_combat and victim and (has_aura(48108) or has_aura(383874)) -> cast 11366 victim
# Fire Blast without Hot Streak! (SimulationCraft's fireblast list): `in_flight` counts this mage's Pyroblast, Fireball,
# Phoenix Flames, Scorch and Frostfire Bolt still travelling (`hot_streak_spells_in_flight`). A crit that lands while
# Hot Streak! is up is lost (spell_mage_hot_streak), so Fire Blast does not complete Hot Streak! ahead of a travelling crit.
# Inside Combustion or Hyperthermia every hit crits: Fire Blast fires while in flight + Heating Up is at most one, and with
# two or more the bot holds until the travelling spell lands and makes Hot Streak!. Outside them Fire Blast fires on
# Heating Up with nothing in flight; SimulationCraft casts it during the next Fireball (`use_while_casting`), but this
# engine starts no rule while the bot casts, so between casts the bot's own last Fireball is always in flight: with two
# or more charges banked it fires anyway rather than let a charge recharge unused.
when knows(108853) and self_level >= 32 and ready(108853) and in_combat and victim and not has_aura(48108) and (((has_aura(190319) or has_aura(383874)) and in_flight(11366, 133, 257541, 2948, 431044) + has_aura(48107) <= 1) or (not has_aura(190319) and not has_aura(383874) and has_aura(48107) and (in_flight(11366, 133, 257541, 2948, 431044) == 0 or charges(108853) >= 2))) -> cast 108853 victim
when in_combat and victim and (has_aura(190319) or has_aura(383874)) and not has_aura(48108) and in_flight(11366, 133, 257541, 2948, 431044) + has_aura(48107) >= 2 -> noop
# Item 1317: Fire Blast (319836) until the level-32 Fire Blast 108853 replaces it; Arcane Explosion on two melee enemies.
when knows(319836) and not knows(108853) and ready(319836) and victim and in_combat -> cast 319836 victim
when knows(1449) and ready(1449) and in_combat and melee_attackers_within(10) >= 2 and self_mana_pct >= 40 -> cast 1449 self
# Pyroclasm 269651: the empowered Pyroblast (Flamestrike at 3+ enemies with Fuel the Fire).
when knows(1254851) and knows(416094) and ready(1254851) and in_combat and victim and has_aura(269651) and target_enemies_within(8) >= 3 and not is_moving -> cast 1254851
when knows(11366) and ready(11366) and in_combat and victim and has_aura(269651) and not is_moving -> cast 11366 victim
# Scorch: on the move, on Heat Shimmer 458964, and with Scald 450746 below 30% target health (scorch_execute).
when knows(2948) and self_level >= 13 and ready(2948) and in_combat and victim and (is_moving or has_aura(458964) or (knows(450746) and victim_info and victim_max_hp > 0 and (victim_hp * 100) / victim_max_hp <= 30)) -> cast 2948 victim
# Filler: Frostfire Bolt when talented, else Fireball.
when knows(431044) and ready(431044) and in_combat and victim and not is_moving -> cast 431044 victim
when knows(133) and self_level >= 10 and ready(133) and in_combat and victim and not (is_moving and not can_cast_while_moving(133)) -> cast 133 victim
