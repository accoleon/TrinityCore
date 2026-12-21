strategy native
spec 103
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_druid.dsl

# step 0: 106839 Skull Bash
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
include _kits/kick.dsl 106839 26
# The controller's dispel order (BotDispelPlan) names Remove Corruption 2782 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 2782
# step 1: 22812 Barkskin
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 22812 10
include _kits/defend_hp.dsl 22812 10 35
# Survival Instincts 61336 on the bot's own deadly projection too (the +24 reference Feral, Rq8vjW6TXLaMwYPA#1, casts it at
# The Hoardmonger's second bellow, 49.9 s, when its Barkskin is still recovering from the first).
include _kits/defend_deadly.dsl 61336 10
# Survival Instincts 61336 on a hurt druid (the +24 reference Feral, Rq8vjW6TXLaMwYPA#1: 25 s into its first stand).
when in_combat and knows(61336) and ready(61336) and self_hp_pct <= 50 and not has_aura(61336) -> cast 61336
# On a party-wide hit on its way that lands on the druid (projected to lose 20 percent within 3 s while three or more members
# other than the tank are projected to lose 20 percent within 4 s: Feast of Misery's ticks), in a party: Barkskin; Survival
# Instincts when the druid is projected to lose half its health within 4 s or stands at 60 percent or less. The reference
# Feral (Rq8vjW6TXLaMwYPA#1, +24) casts Barkskin at two of the four Feast of Misery casts (37.6 s, 134.4 s).
when in_combat and knows(22812) and ready(22812) and group_members < 10 and not has_aura(22812) and not has_aura(61336) and projected_loss_pct(3000) >= 20 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 3 -> cast 22812 self
when in_combat and knows(61336) and ready(61336) and group_members < 10 and not has_aura(61336) and not has_aura(22812) and (projected_loss_pct(4000) >= 50 or self_hp_pct <= 60) and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 3 -> cast 61336
# step 2: 1126 Mark of the Wild
when knows(1126) and self_level >= 9 and ready(1126) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1126)) and not weapon_imbued(1126) and not poison_class_up(1126) and not heal_not_needed(1126) and not dot_still_running(1126) -> cast 1126
# step 3: 768 Cat Form
include _kits/buff.dsl 768 10
# step 4: 5217 Tiger's Fury (on cooldown; Killing Strikes makes the first one after entering combat give Ravage)
# Tiger's Fury and Incarnation wait for the chained gather's pack to stack on the tank (`pack_stacked(8, 70)`): the reference
# Feral casts both 5.0 s into its first stand, into 17 creatures (Rq8vjW6TXLaMwYPA#1, +24).
when knows(5217) and self_level >= 10 and ready(5217) and in_combat and victim and pack_stacked(8, 70) and not own_aura_up(5217) -> cast 5217
# step 5: 102543 Incarnation: Avatar of Ashamane (the talent that replaces Berserk: the reference casts it on cooldown), else 106951 Berserk
when knows(102543) and self_level >= 10 and ready(102543) and in_combat and victim and pack_stacked(8, 70) and not own_aura_up(102543) -> cast 102543
when knows(106951) and not knows(102543) and self_level >= 10 and ready(106951) and in_combat and victim and pack_stacked(8, 70) and not own_aura_up(106951) -> cast 106951
# step 6: 1244258 Chomp
include _kits/buff.dsl 1244258 10
# step 7: 274837 Feral Frenzy (5 combo points over its channel: cast at 2 or fewer, as SimulationCraft's Feral list does).
# With the Frantic Frenzy talent the core casts this row as Frantic Frenzy 1243807 (a spell override), so it is held as the
# Frantic Frenzy row below is: for the stacked pack and a target in melee reach.
when knows(274837) and self_level >= 10 and ready(274837) and in_combat and victim and pack_stacked(8, 70) and target_distance <= 5 and (power(4) <= 2 or (knows(1243807) and own_aura_up(5217) and target_enemies_within(8) >= 2)) -> cast 274837 victim
# step 8: 1243807 Frantic Frenzy
# Frantic Frenzy waits for the chained gather's pack to stack on the tank (`pack_stacked(8, 70)`), as Tiger's Fury and Incarnation do:
# its five strikes each claw every enemy within 8 yd of the struck one, so it goes on the collapsed pack at the stand (the
# +24 reference Feral, Rq8vjW6TXLaMwYPA#1: 219 hits a cast at its first stand), and only with its target in melee reach:
# the core takes the cast with no unit in range (its targets are a cone in front of the druid, else the cast target) and
# the strikes then miss a target 20-60 yd away (every i1903bw/i1903by stand cast: 0 hits).
# SimulationCraft's cooldown list casts it inside Tiger's Fury on two or more enemies, else at 2 combo points or fewer (its
# strikes award 5): the reference casts it 1.4 s after Tiger's Fury at its first stand, into 14 creatures.
when knows(1243807) and self_level >= 10 and ready(1243807) and in_combat and victim and pack_stacked(8, 70) and target_distance <= 5 and (power(4) <= 2 or (own_aura_up(5217) and target_enemies_within(8) >= 2)) -> cast 1243807 victim
# step 9: 391528 Convoke the Spirits (inside Tiger's Fury)
when knows(391528) and self_level >= 48 and ready(391528) and in_combat and victim and has_aura(5217) -> cast 391528 victim
# Incarnation 252071 turns Prowl 5215 into 102547 (aura 332) and allows it once in combat: the Prowl spends 252071
# (spell_dru_incarnation_prowl). The reference casts it once per Incarnation and opens a Rake from stealth (Pouncing
# Strikes 390772; SimulationCraft `rake,if=buff.prowl.up|buff.shadowmeld.up`).
when knows(5215) and in_combat and victim and has_aura(252071) and not has_aura(102547) and not has_aura(5215) -> cast 5215
when knows(1822) and in_combat and victim and (has_aura(102547) or has_aura(5215)) and ready(1822) -> cast 1822 victim
# The finishers wait for 5 combo points (power 4), as SimulationCraft's Feral list spends them; Ferocious Bite also goes
# under Apex Predator's Craving 391882 (a free bite at full damage). Ravage 441585 turns the Ferocious Bite cast into
# Ravage 441591. Two enemies in cleave range of the target (the twins of The Twin Fangs) make Primal Wrath the Rip: it
# puts Rip on every enemy within 10 yd. SimulationCraft's aoe_finisher recasts it when the target's Rip has under 6.5 s
# left outside Incarnation (the pandemic window inside it); not on `boss_missing_my_aura`, which at +24 takes every trash
# creature within 40 yd (20 times the druid's health) and recast Primal Wrath every 1-3 s on creatures out of its reach, and the +24 reference Feral (Rq8vjW6TXLaMwYPA#1)
# casts it every 8 s with bites between; three or more enemies within 8 yd without the druid's Rip also recast it when they
# outnumber the ripped ones there (one newcomer, or a few arriving at a ripped pack, does not spend the combo points). One target refreshes Rip inside its pandemic window (30% of 19.2 s at 5 combo points with Circle of
# Life and Death: 5.7 s), so the combo points go to Ferocious Bite in between.
# step 10: 22568 Ferocious Bite (Apex Predator's Craving)
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and has_aura(391882) -> cast 22568 victim
# step 11: 285381 Primal Wrath, also held for the chained gather's pack to stack on the tank (the reference: +5 s into 17
# creatures at its first stand, +7 s at route pull 10, none in the gather). It goes out when three or more, or half or more,
# of the enemies within 8 yd have no Rip of the druid's or one with 4.5 s or less left (the 5-point Primal Wrath Rip lasts
# 9.6 s with Circle of Life and Death; its pandemic carry is 2.9 s, and the extra margin keeps Rip, its Tear and the Apex
# Predator's Craving procs its ticks roll on every enemy); the other finishers go to Ferocious Bite, whose Rampant Ferocity
# strikes every enemy within 8 yd of the bite's target. SimulationCraft's aoe_finisher: `primal_wrath,target_if=min:remains` in the
# pandemic window, else `ferocious_bite` with Rampant Ferocity; the +24 reference (Rq8vjW6TXLaMwYPA#1) at 7+ targets casts
# Primal Wrath 7.5 times a minute and Ferocious Bite or Ravage 20 times, every 8-11 s between Primal Wraths.
when knows(285381) and self_level >= 10 and ready(285381) and victim and in_combat and pack_stacked(8, 70) and power(4) >= 5 and target_enemies_within(8) >= 2 and (count(nearby_enemies, distance <= 8 and not has_my_aura(1079, 4500)) >= 3 or count(nearby_enemies, distance <= 8 and not has_my_aura(1079, 4500)) * 2 >= count(nearby_enemies, distance <= 8)) -> cast 285381 victim
# step 12: 1079 Rip (one target)
when knows(1079) and self_level >= 21 and ready(1079) and in_combat and victim and power(4) >= 5 and target_enemies_within(8) < 2 and target_aura_remaining(1079) <= 5700 -> cast 1079 victim
# step 13: 22568 Ferocious Bite at 50 Energy or more: its 25 Energy cost and the 25 extra Energy it consumes for up to 100%
# more damage (the reference Feral bites at a median of 106 Energy). The builders below need 4 combo points or fewer, so at 5
# the druid pools Energy for the bite.
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and power(4) >= 5 and power(3) >= 50 -> cast 22568 victim
# The builders run below 5 combo points: Rake kept on the target and on every boss (its bleed 155722 refreshed at
# 4.5 s left), Swipe on two or more enemies in cleave range of the target (the retail Feral on The Twin Fangs builds
# with Swipe, 17 casts a minute, and Shreds 1.5 a minute), else Shred.
# step 14: 1822 Rake (target)
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_aura_remaining(155722) <= 4500 -> cast 1822 victim
# step 15: 1822 Rake (another boss), not in a pack: at +24 `boss_missing_my_aura` takes any trash creature within 40 yd
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and power(4) <= 4 and target_enemies_within(8) < 3 and boss_missing_my_aura(155722, 4500) -> cast 1822 boss_missing_my_aura(155722, 4500)
# Double-Clawed Rake 391700 in a pack (SimulationCraft aoe_builder `rake,target_if=refreshable` before Swipe, the +24
# reference Feral's Rake bleed on 20 enemies in 125 s): Rake the nearest enemy within 5 yd without the druid's Rake before Swipe,
# inside Incarnation/Berserk and on Clearcasting 135700 too (the aoe_builder's Rake line precedes both Swipe lines, and the
# reference opens its first stand with four Double-Clawed Rakes, 32.4-35.4 s, before its Swipes).
when knows(1822) and knows(391700) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_enemies_within(8) >= 2 and enemy_without_my_aura(155722, 5) -> cast 1822 enemy_without_my_aura(155722, 5)
# step 16: 1249752 Waiting for Energy
include _kits/buff.dsl 1249752 10
# step 17: 213764 Swipe (every enemy within 8 yd of the druid)
when knows(213764) and self_level >= 10 and ready(213764) and victim and in_combat and power(4) <= 4 and target_enemies_within(8) >= 2 -> cast 213764 victim
# step 18: 5221 Shred
when knows(5221) and self_level >= 5 and ready(5221) and in_combat and victim and power(4) <= 4 -> cast 5221 victim
