strategy native
spec 62
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `arcane_blast`): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(30451) and ready(30451) and not is_moving and prepull_opener(30451) -> cast 30451 prepull_target
#
# Item 1143: the Midnight Arcane priority (SimulationCraft midnight mage_arcane.simc, Sunfury list) at the spells a
# level-22 Arcane Mage knows. Arcane Charges are power 16 (maximum 4); Arcane Blast builds one a cast, Arcane Barrage
# spends them all at the maximum (each charge adds the Arcane Charge 36032 damage stack). Arcane Missiles only on
# Clearcasting 263725 (79684: 12% from Arcane Blast, Arcane Barrage, Arcane Explosion, Arcane Missiles, Touch of the
# Magi). Touch of the Magi with Arcane Surge; Arcane Orb on its cooldown;
# Arcane Explosion only with 3+ enemies inside its 10 yards and charges to build; Evocation below 10% mana; a Barrage
# when mana runs under 15% or Arcane Blast is not castable (moving).

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
include _kits/lust.dsl 80353 80000000

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_mage.dsl
#
# Conjured items (roadmap item 668, 471 Phase 4a): inside a rest, with no food or drink in the bags,
# conjure some - 190336 casts 116136 solo (Conjured Mana Pudding 80610, food and drink at once) and
# the recovery rules above then use it. Only inside a rest (user 2026-10-27): the rest holds the bot
# still for the 3 s cast.
include _kits/rest_food.dsl 190336
#
# Party table (roadmap item 869, 471 Phase 4b): at an LFG run's first gather, before the first pull,
# place the Refreshment Table - in a group 190336 casts 167145 (GO 233282, 50 charges, party only),
# and the dungeon manager has each member take its Conjured Mana Bun 113509 from it. `first_gather`
# turns false once this bot has placed its object for the run, so the table goes down once per run.
include _kits/gather_self.dsl 190336

# step 0: 2139 Counterspell
include _kits/kick.dsl 2139 7
# The controller's dispel order (BotDispelPlan) names Remove Curse 475 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 475
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 235450 235450 40
include _kits/defend_periodic.dsl 45438
# step 1: 45438 Ice Block
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 45438 10
include _kits/defend_hp.dsl 45438 10 25
# step 2: 1459 Arcane Intellect
when knows(1459) and self_level >= 8 and ready(1459) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1459)) and not weapon_imbued(1459) and not poison_class_up(1459) and not heal_not_needed(1459) and not dot_still_running(1459) -> cast 1459

# Item 1317: pack rows - Prismatic Barrier, Frost Nova (not with a living group tank) and Arcane Explosion when melee enemies reach the bot.
# Prismatic Barrier is a defensive: with a living group tank only when the bot's own health is down or its projection is
# deadly (retail Arcane mages in a raid cast it under once a minute); without one, also for melee enemies on the bot.
# A bleed or another aura that would take it below that is answered as it lands (`aura_lowest_pct`). Never
# twice in a row: a hit that breaks the first shield at once would otherwise spend the second charge on the next tick.
when knows(235450) and ready(235450) and in_combat and not has_aura(235450) and last_cast_spell_id != 235450 and (self_hp_pct <= 60 or self_deadly or (group_members < 10 and aura_lowest_pct <= 60) or (not (group_tank and group_tank_hp > 0) and (melee_attackers_within(8) >= 1 or attackers >= 2))) -> cast 235450 self
when knows(122) and ready(122) and in_combat and not (group_tank and group_tank_hp > 0) and (melee_attackers_within(8) >= 2 or (melee_attackers_within(8) >= 1 and self_hp_pct <= 60)) -> cast 122 self
when knows(1449) and ready(1449) and in_combat and melee_attackers_within(10) >= 3 and self_mana_pct >= 15 -> cast 1449 self

# Mirror Image: the logged mages press it beside the pack they fight, the nearest creature 7 yards off in the median, about once in three
# minutes, ahead of heavy damage more often than hurt. With Refractive Images 1309497 it prevents and delays 30 percent of every hit for its 15 s.
# The images fight the mage's target by themselves: they are called with it in their reach and where they wake nothing (`summons_fit`), and
# creatures that do not fight are no pack.
when knows(55342) and ready(55342) and in_combat and victim and summons_fit(40) and (self_hp_pct <= 60 or self_deadly or ((boss_fight or enemy_cluster_count(12, 40) >= 5) and ready_ms(55342) >= 60000)) -> cast 55342 self

# Cooldowns: Arcane Surge in a boss fight (`boss_fight`: a raid's encounter, a boss, or outside a raid a victim of ten
# times the bot's health), so raid trash does not spend it seconds before the boss pull; Touch of the Magi inside Arcane
# Surge 365362 or with Arcane Surge more than 30 s away (actions.cooldowns:
# touch_of_the_magi,if=...&(buff.arcane_surge.up|cooldown.arcane_surge.remains>30)), at any charge count: Arcane Barrage
# refunds the charges it spends (the Arcane Blast after a Barrage reads 4), so a zero-charge gate almost never opens and
# Touch of the Magi waited out whole cooldowns. Touch of the Magi 210824 explodes
# only when it expires, so in a boss fight it goes on a victim with at least 10 M health left, not an add that dies
# inside its 12 s.
when knows(365350) and ready(365350) and in_combat and victim and boss_fight -> cast 365350 victim
when knows(321507) and ready(321507) and in_combat and victim and (has_aura(365362) or not knows(365350) or cd_remaining(365350) > 30000) and (not boss_fight or victim_hp >= 10000000) -> cast 321507 victim
# Sunfury single target (SimulationCraft midnight mage_arcane.simc, actions.sunfury): Arcane Salvo 1242974 (2 stacks per
# Arcane Blast, 1 per Arcane Orb, 4 per Prismatic Bolt, 20 at most) adds 3 percent Arcane Barrage damage per stack, a
# 1 percent per stack chance of Prismatic Bolt, and with Glorious Incandescence one Meteorite per 8 stacks. Arcane Blast
# at 4 Arcane Charges fills until the Salvo is full; Arcane Missiles spends Clearcasting 263725 below 12 stacks.
# Arcane Soul 451038 (after Arcane Surge ends): every Arcane Barrage grants Clearcasting and Arcane Charges and keeps the
# Salvo, so Arcane Barrage is cast for as long as it is up (actions.sunfury: arcane_barrage,if=buff.arcane_soul.up).
when knows(44425) and ready(44425) and in_combat and victim and has_aura(451038) -> cast 44425 victim
# Arcane Missiles spends Clearcasting while its channel (about 8 waves, a stack each) still fits under the 25-stack Salvo,
# and at any Salvo once Clearcasting holds 2+ stacks outside Arcane Soul: a gain at the 3-stack cap is lost, and a
# Missiles channel is worth more than the Salvo stacks it overfills.
# A Prismatic Bolt (1295924) with the Salvo near its maximum is followed by Arcane Barrage at once: another Missiles channel would overfill it.
when knows(44425) and ready(44425) and in_combat and victim and last_cast_spell_id == 1295924 and max_power(16) > 0 and power(16) >= max_power(16) and aura_stacks(1242974) >= 20 -> cast 44425 victim
when knows(5143) and ready(5143) and in_combat and victim and has_aura(263725) and (aura_stacks(1242974) < 18 or (aura_stacks(263725) >= 2 and not has_aura(451038))) -> cast 5143 victim
# Prismatic Bolt (the Arcane Blast button while Prismatic Bolt! 1295942 is up: the cast resolves the override).
when knows(30451) and has_aura(1295942) and ready(30451) and in_combat and victim -> cast 30451 victim
# Arcane Barrage at the maximum Arcane Charges with a full Salvo (25 stacks with the Sunfury talents), and with any charge
# when mana is under 15 percent. Retail Arcane mages fire Arcane Barrage at the full Salvo: Intuition 1223797 (the full
# Salvo's +25%) is on nearly every one of their Barrages, so neither the Clearcasting-and-12-stacks Barrage nor a Barrage
# ahead of Touch of the Magi is taken.
when knows(44425) and ready(44425) and in_combat and victim and max_power(16) > 0 and power(16) >= max_power(16) and aura_stacks(1242974) >= 25 -> cast 44425 victim
# Low mana: not inside Arcane Surge (it spends the mana and then refills it), where the Barrage would spend the charges
# and a short Salvo during the damage window.
when knows(44425) and ready(44425) and in_combat and victim and power(16) >= 1 and self_mana_pct < 15 and not has_aura(365362) -> cast 44425 victim
# Evocation below 10 percent mana (level 27).
when knows(12051) and ready(12051) and in_combat and self_mana_pct < 10 -> cast 12051 self
# Charge builders ahead of Arcane Blast: Arcane Orb on its cooldown (Arcane Barrage refunds the charges it spends, so a
# below-3-charges gate kept it near 1.5 casts a minute against the reference mage's 2.5; it is instant, so it also fills
# a moving global cooldown), Arcane Explosion with 3+ enemies within 10 yards.
when knows(153626) and ready(153626) and in_combat and victim -> cast 153626 victim
# Not with the Sunfury tree (Spellfire Spheres 448601): its Arcane Blast and Arcane Orb carry the charges on a pack too (actions.sunfury).
when knows(1449) and not knows(448601) and ready(1449) and in_combat and enemies_within(10) >= 3 and power(16) < max_power(16) -> cast 1449 self
# Item 1317: two melee enemies on the bot with mana to spare: Arcane Explosion.
# Not with the Sunfury tree (Spellfire Spheres 448601): its Arcane Blast and Arcane Orb carry the charges on a pack too (actions.sunfury).
when knows(1449) and not knows(448601) and ready(1449) and in_combat and melee_attackers_within(10) >= 2 and self_mana_pct >= 40 -> cast 1449 self
# Arcane Blast: the builder and the filler.
when knows(30451) and ready(30451) and in_combat and victim -> cast 30451 victim
# Arcane Blast not castable (moving, out of mana): Arcane Barrage with any charge (it refunds the charges it spends, so a
# short-Salvo Barrage costs only its Salvo stacks), else Arcane Explosion with 3+ enemies within 10 yards and no
# Clearcasting: Clearcasting makes the next Arcane Explosion free and is spent on it, and a single-target Arcane
# Explosion is a few thousand damage against an Arcane Missiles channel's two hundred thousand. No Fire Blast: an Arcane
# mage's Fire Blast 319836 resolves to Arcane Barrage, which at zero Arcane Charges deals a fraction of a charged one and
# spends the Arcane Salvo stacks.
when knows(44425) and ready(44425) and in_combat and victim and power(16) >= 1 -> cast 44425 victim
when knows(1449) and ready(1449) and in_combat and enemies_within(10) >= 3 and not has_aura(263725) -> cast 1449 self
