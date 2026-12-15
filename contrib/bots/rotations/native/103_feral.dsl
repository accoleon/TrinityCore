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
when in_combat and role == tank and untaunted_enemy and ready(taunt) -> cast taunt untaunted
when knows(106839) and self_level >= 26 and ready(106839) and victim and in_combat and interruptible_caster -> cast 106839 victim
# step 1: 22812 Barkskin
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(22812) and self_level >= 10 and ready(22812) and in_combat and self_deadly and not has_aura(22812) -> cast 22812 self
when knows(22812) and self_level >= 10 and ready(22812) and in_combat and self_hp_pct <= 35 -> cast 22812 self
# step 2: 1126 Mark of the Wild
when knows(1126) and self_level >= 9 and ready(1126) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1126)) and not weapon_imbued(1126) and not poison_class_up(1126) and not heal_not_needed(1126) and not dot_still_running(1126) -> cast 1126
# step 3: 768 Cat Form
when knows(768) and self_level >= 10 and ready(768) and in_combat and not own_aura_up(768) and not weapon_imbued(768) and not poison_class_up(768) and not heal_not_needed(768) and not dot_still_running(768) -> cast 768
# step 4: 5217 Tiger's Fury (on cooldown; Killing Strikes makes the first one after entering combat give Ravage)
when knows(5217) and self_level >= 10 and ready(5217) and in_combat and victim and not own_aura_up(5217) -> cast 5217
# step 5: 106951 Berserk
when knows(106951) and self_level >= 10 and ready(106951) and in_combat and victim and not own_aura_up(106951) -> cast 106951
# step 6: 1244258 Chomp
when knows(1244258) and self_level >= 10 and ready(1244258) and in_combat and not own_aura_up(1244258) and not weapon_imbued(1244258) and not poison_class_up(1244258) and not heal_not_needed(1244258) and not dot_still_running(1244258) -> cast 1244258
# step 7: 274837 Feral Frenzy (5 combo points over its channel: cast at 2 or fewer, as SimulationCraft's Feral list does)
when knows(274837) and self_level >= 10 and ready(274837) and in_combat and victim and power(4) <= 2 -> cast 274837 victim
# step 8: 1243807 Frantic Frenzy
when knows(1243807) and self_level >= 10 and ready(1243807) and in_combat and victim and power(4) <= 2 -> cast 1243807 victim
# step 9: 391528 Convoke the Spirits (inside Tiger's Fury)
when knows(391528) and self_level >= 48 and ready(391528) and in_combat and victim and has_aura(5217) -> cast 391528 victim
# The finishers wait for 5 combo points (power 4), as SimulationCraft's Feral list spends them; Ferocious Bite also goes
# under Apex Predator's Craving 391882 (a free bite at full damage). Ravage 441585 turns the Ferocious Bite cast into
# Ravage 441591. Two enemies in cleave range of the target (the twins of The Twin Fangs) make Primal Wrath the Rip: it
# puts Rip on every enemy within 10 yd, refreshed when the target's or a boss's Rip has 6.5 s or less left.
# step 10: 22568 Ferocious Bite (Apex Predator's Craving)
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and has_aura(391882) -> cast 22568 victim
# step 11: 285381 Primal Wrath
when knows(285381) and self_level >= 10 and ready(285381) and victim and in_combat and power(4) >= 5 and target_enemies_within(8) >= 2 and (target_aura_remaining(1079) <= 6500 or boss_missing_my_aura(1079, 6500)) -> cast 285381 victim
# step 12: 1079 Rip (one target)
when knows(1079) and self_level >= 21 and ready(1079) and in_combat and victim and power(4) >= 5 and target_enemies_within(8) < 2 and target_aura_remaining(1079) <= 7200 -> cast 1079 victim
# step 13: 22568 Ferocious Bite
when knows(22568) and self_level >= 7 and ready(22568) and in_combat and victim and power(4) >= 5 -> cast 22568 victim
# The builders run below 5 combo points: Rake kept on the target and on every boss (its bleed 155722 refreshed at
# 4.5 s left), Swipe on two or more enemies in cleave range of the target (the retail Feral on The Twin Fangs builds
# with Swipe, 17 casts a minute, and Shreds 1.5 a minute), else Shred.
# step 14: 1822 Rake (target)
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and victim and power(4) <= 4 and target_aura_remaining(155722) <= 4500 -> cast 1822 victim
# step 15: 1822 Rake (another boss)
when knows(1822) and self_level >= 10 and ready(1822) and in_combat and power(4) <= 4 and boss_missing_my_aura(155722, 4500) -> cast 1822 boss_missing_my_aura(155722, 4500)
# step 16: 1249752 Waiting for Energy
when knows(1249752) and self_level >= 10 and ready(1249752) and in_combat and not own_aura_up(1249752) and not weapon_imbued(1249752) and not poison_class_up(1249752) and not heal_not_needed(1249752) and not dot_still_running(1249752) -> cast 1249752
# step 17: 213764 Swipe (every enemy within 8 yd of the druid)
when knows(213764) and self_level >= 10 and ready(213764) and victim and in_combat and power(4) <= 4 and target_enemies_within(8) >= 2 -> cast 213764 victim
# step 18: 5221 Shred
when knows(5221) and self_level >= 5 and ready(5221) and in_combat and victim and power(4) <= 4 -> cast 5221 victim
