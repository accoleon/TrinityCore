strategy native
spec 64
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `frostbolt` (`glacial_spike` needs the icicles a fight builds)): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(116) and ready(116) and not is_moving and prepull_opener(116) -> cast 116 prepull_target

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
# Item 1317: pack rows - Ice Barrier, Frost Nova (not with a living group tank), Cone of Cold and Arcane Explosion when melee enemies reach the bot.
when knows(11426) and ready(11426) and in_combat and not has_aura(11426) and (melee_attackers_within(8) >= 1 or attackers >= 2 or self_hp_pct <= 80) -> cast 11426 self
when knows(122) and ready(122) and in_combat and not (group_tank and group_tank_hp > 0) and (melee_attackers_within(8) >= 2 or (melee_attackers_within(8) >= 1 and self_hp_pct <= 60)) -> cast 122 self
when knows(120) and ready(120) and victim and in_combat and melee_attackers_within(8) >= 3 -> cast 120 victim
when knows(1449) and ready(1449) and in_combat and melee_attackers_within(10) >= 3 and self_mana_pct >= 15 -> cast 1449 self
# Arcane Intellect.
when knows(1459) and self_level >= 8 and ready(1459) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1459)) and not weapon_imbued(1459) and not poison_class_up(1459) and not heal_not_needed(1459) and not dot_still_running(1459) -> cast 1459
# Single target, after SimulationCraft's midnight mage_frost list (frostfire and spellslinger) and the retail raid finder
# cast mix on The Twin Fangs (Ice Lance 8-20/min, Flurry 3.6-7.9, Frostbolt or Frostfire Bolt 6-14, Glacial Spike 2.4-3.8,
# Ray of Frost 1.1-1.5, Frozen Orb 0.6-1.8). Every damage rule names the victim.
# Glacial Spike: the Frostbolt button while the Icicles transform 1222865 is up (the cast resolves the override).
when knows(116) and has_aura(1222865) and ready(116) and in_combat and victim and not is_moving -> cast 116 victim
# Flurry on Brain Freeze 190446 (the proc reset a charge and the next Flurry deals more damage).
when knows(44614) and has_aura(190446) and ready(44614) and victim and in_combat -> cast 44614 victim
# Ice Lance at two Fingers of Frost 44544 charges.
when knows(30455) and ready(30455) and victim and in_combat and aura_stacks(44544) >= 2 -> cast 30455 victim
# Ray of Frost on cooldown, standing.
when knows(205021) and ready(205021) and in_combat and victim and not is_moving -> cast 205021 victim
# Frozen Orb on cooldown.
when knows(84714) and ready(84714) and in_combat and victim -> cast 84714 victim
# Blizzard at 3+ enemies on the target or on the bot.
when knows(190356) and ready(190356) and victim and in_combat and (target_enemies_within(10) >= 3 or melee_attackers_within(10) >= 3) -> cast_at 190356 at victim
# Ice Lance to shatter Freezing 1221389, after SimulationCraft's lists: Frostfire (Frostfire Bolt 431044 known) at 12+
# stacks; Spellslinger on a Fingers of Frost charge or at 6+ stacks.
when knows(30455) and ready(30455) and victim and in_combat and knows(431044) and target_aura_stacks(1221389) >= 12 -> cast 30455 victim
when knows(30455) and ready(30455) and victim and in_combat and not knows(431044) and (has_aura(44544) or target_aura_stacks(1221389) >= 6) -> cast 30455 victim
# Flurry on any charge: its missiles build Freezing.
when knows(44614) and ready(44614) and victim and in_combat -> cast 44614 victim
# Fire Blast while Ice Lance is not learned; Arcane Explosion on two melee enemies.
when knows(319836) and not knows(30455) and ready(319836) and victim and in_combat -> cast 319836 victim
when knows(1449) and ready(1449) and in_combat and melee_attackers_within(10) >= 2 and self_mana_pct >= 40 -> cast 1449 self
# Frostbolt: the builder and the filler.
when knows(116) and ready(116) and in_combat and victim and not is_moving -> cast 116 victim
# Moving: Ice Lance.
when knows(30455) and ready(30455) and in_combat and victim -> cast 30455 victim
