strategy native
spec 261
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_rogue.dsl

# step 0: 1766 Kick
include _kits/kick.dsl 1766 6
# step 1: 5277 Evasion
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 5277 21
include _kits/defend_hp.dsl 5277 21 35
# Cloak of Shadows takes a magic debuff that would cost 60 percent or more of the rogue's health off it at once: one application
# fewer for the healer's cure, which the dispel plan spends on another bearer meanwhile
# (`BotDispelPlan::Config::SelfCureLossPct`). Held for a raid damage window that needs it.
when in_combat and knows(31224) and ready(31224) and aura_loss_pct(1) >= 60 and not defensive_held -> cast 31224
# Shiv 5938 on an enraged enemy in melee reach: it removes the enrage.
include _kits/soothe_enrage.dsl 5938
# step 2: 8679 Wound Poison
include _kits/buff.dsl 8679 23
# step 3: 315584 Instant Poison
include _kits/buff.dsl 315584 10
# step 4: 381637 Atrophic Poison
include _kits/buff.dsl 381637 10
# step 5: 5761 Numbing Poison
include _kits/buff.dsl 5761 54
# step 6: 3408 Crippling Poison
include _kits/buff.dsl 3408 10
# step 7: 121471 Shadow Blades - a talent a level-18 bot holds; used on engage while the target has half its health or more
when knows(121471) and ready(121471) and victim and in_combat and (victim_hp * 100) / victim_max_hp >= 50 -> cast 121471
# step 8: 426591 Goremaw's Bite
include _kits/buff.dsl 426591 10
# step 9: 185313 Shadow Dance
include _kits/buff.dsl 185313 22
# step 10: 315496 Slice and Dice - +50% attack speed; kept up at 2-3 combo points while it is down or about to fall off, before the finisher
when knows(315496) and ready(315496) and victim and in_combat and power(4) >= 2 and power(4) < max_power(4) - 1 and self_aura_remaining(315496) <= 2000 and (victim_hp * 100) / victim_max_hp >= 25 -> cast 315496
# step 10a: 319175 Black Powder - the finisher on 3 or more enemies
when knows(319175) and ready(319175) and in_combat and power(4) >= max_power(4) - 1 and target_enemies_within(10) >= 3 -> cast 319175
# step 14: 280719 Secret Technique
when knows(280719) and self_level >= 25 and ready(280719) and in_combat and power(4) >= max_power(4) - 1 and not own_aura_up(280719) and not weapon_imbued(280719) and not poison_class_up(280719) and not heal_not_needed(280719) and not dot_still_running(280719) -> cast 280719
# step 10b: 196819 Eviscerate - the finisher at 4 or more combo points (Cut to the Chase 51667 extends Slice and Dice by 3 s per combo point)
when knows(196819) and ready(196819) and victim and in_combat and power(4) >= max_power(4) - 1 -> cast 196819 victim
# step 11: 197835 Shuriken Storm - the builder on 2 or more enemies; waits for its energy
when knows(197835) and ready(197835) and victim and in_combat and target_enemies_within(10) >= 2 -> cast 197835 victim pool
# step 12: 185438 Shadowstrike
include _kits/buff.dsl 185438 10
# step 13: 1752 Sinister Strike (-> Backstab 53) - the single-target builder; waits for its energy so no lower rule spends it
when knows(1752) and ready(1752) and victim and in_combat -> cast 1752 victim pool
# step 16: 114014 Shuriken Toss - only out of melee
when knows(114014) and ready(114014) and victim and in_combat and target_distance > 8 -> cast 114014 victim
