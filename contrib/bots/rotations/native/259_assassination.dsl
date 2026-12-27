strategy native
spec 259
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_rogue.dsl

# step 0: 1766 Kick
include _kits/kick.dsl 1766 6
# step 1: 5277 Evasion
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# A hit already aimed at the rogue (a mark it carries): Feint as it is about to land, Cloak of Shadows and then Evasion when Feint is not back.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and marked_hit_pct(1500) >= 40 -> cast 1966
when in_combat and knows(31224) and ready(31224) and not has_aura(1966) and marked_hit_pct(900) >= 60 -> cast 31224
when in_combat and knows(5277) and ready(5277) and not has_aura(1966) and not has_aura(31224) and marked_physical_pct(700) >= 60 -> cast 5277
include _kits/defend_deadly.dsl 5277 21
include _kits/defend_hp.dsl 5277 21 35
# Cloak of Shadows takes a magic debuff that would cost 60 percent or more of the rogue's health off it at once: one application
# fewer for the healer's cure, which the dispel plan spends on another bearer meanwhile
# (`BotDispelPlan::Config::SelfCureLossPct`). Held for a raid damage window that needs it.
when in_combat and knows(31224) and ready(31224) and aura_loss_pct(1) >= 60 and not defensive_held -> cast 31224
# Shiv 5938 on an enraged enemy in melee reach: it removes the enrage.
include _kits/soothe_enrage.dsl 5938
# step 2: 2823 Deadly Poison
include _kits/buff.dsl 2823 13
# step 3: 381664 Amplifying Poison
include _kits/buff.dsl 381664 10
# step 4: 8679 Wound Poison
include _kits/buff.dsl 8679 23
# step 5: 315584 Instant Poison
include _kits/buff.dsl 315584 10
# step 6: 381637 Atrophic Poison
include _kits/buff.dsl 381637 10
# step 7: 5761 Numbing Poison
include _kits/buff.dsl 5761 54
# step 8: 3408 Crippling Poison
include _kits/buff.dsl 3408 10
# step 9: 360194 Deathmark
include _kits/buff.dsl 360194 10
# step 10: 385627 Kingsbane
include _kits/buff.dsl 385627 10
# step 11: 196819 Eviscerate
when knows(196819) and self_level >= 10 and ready(196819) and in_combat and power(4) >= max_power(4) - 1 and not own_aura_up(196819) and not weapon_imbued(196819) and not poison_class_up(196819) and not heal_not_needed(196819) and not dot_still_running(196819) -> cast 196819
# step 12: 315496 Slice and Dice
when knows(315496) and self_level >= 9 and ready(315496) and in_combat and power(4) >= max_power(4) - 1 and not own_aura_up(315496) and not weapon_imbued(315496) and not poison_class_up(315496) and not heal_not_needed(315496) and not dot_still_running(315496) -> cast 315496
# step 13: 1943 Rupture
when knows(1943) and self_level >= 13 and ready(1943) and in_combat and power(4) >= max_power(4) - 1 and not own_aura_up(1943) and not weapon_imbued(1943) and not poison_class_up(1943) and not heal_not_needed(1943) and not dot_still_running(1943) -> cast 1943
# step 14: 8676 Ambush
include _kits/buff.dsl 8676 7
# step 15: 703 Garrote
include _kits/buff.dsl 703 11
# step 16: 1247227 Crimson Tempest
when knows(1247227) and self_level >= 10 and ready(1247227) and victim and in_combat and power(4) >= max_power(4) - 1 and target_enemies_within(10) >= 2 -> cast 1247227 victim
# step 17: 51723 Fan of Knives
include _kits/buff.dsl 51723 19
# step 18: 1752 Sinister Strike
include _kits/buff.dsl 1752 10
# step 19: 185565 Poisoned Knife
include _kits/buff.dsl 185565 29
