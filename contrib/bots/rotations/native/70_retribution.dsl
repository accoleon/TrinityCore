strategy native
spec 70
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
# Of two kinds of damage potion the Potion of Recklessness 1236994 is drunk first, as the +24 reference Retribution (GLnc8tjfHygRvNd4#13)
# does in its first gather and at two of its bosses; the shared rule below drinks the other kind.
when in_combat and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) -> use_item damage_potion 1236994
include _shared/trinkets.dsl
include _shared/leaving_paladin.dsl

# 1. Devotion Aura 465 stays up in and out of combat: the paladin aura is a permanent self-buff that a
#    death or a cancelled aura removes, and nothing else in this rotation recasts it.
when knows(465) and ready(465) and not has_aura(465) -> cast 465 self

# step 0: 96231 Rebuke
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
include _kits/kick.dsl 96231 27
# The controller's dispel order (BotDispelPlan) names Cleanse Toxins 213644 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 213644
# Gap closer: Divine Steed 190784 (a 100% speed mount, off the global cooldown) while the victim is more than 20 yd away,
# the SimulationCraft `divine_steed,if=movement.distance>...`; one at a time (the race's steed aura is down). A Cavalier
# 230332 build (2 charges) casts it only with both charges banked: one steed per recharge, the 30-60 s per-player spacing
# retail paladins keep.
when in_combat and victim and knows(190784) and ready(190784) and victim_distance > 20 and (not knows(230332) or charges(190784) >= 2) and not has_aura(221883) and not has_aura(276111) and not has_aura(221887) and not has_aura(276112) and not has_aura(221886) and not has_aura(221885) and not has_aura(294133) and not has_aura(363608) -> cast 190784 self
# step 1: 403876 Divine Protection (Retribution's; 498 is Holy's)
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# In a raid also on the encounter's raid damage event (raid_cooldown_window), as retail Retribution takes its raid damage under it.
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 403876 403876 60
when knows(403876) and ready(403876) and in_combat and self_deadly and not has_aura(403876) -> cast 403876 self
when knows(403876) and ready(403876) and in_combat and group_members >= 10 and raid_cooldown_window and not has_aura(403876) -> cast 403876 self
when knows(403876) and ready(403876) and in_combat and self_hp_pct <= 35 -> cast 403876 self
# Lay on Hands 633 on the member the controller's external order names.
include _kits/external_assigned.dsl 633
# Solo self-heals: Lay on Hands 633 on the bot at 20% health (not under Forbearance 25771), then Word of Glory 85673 on
# the bot at 50% health with 3 Holy Power, ahead of the Templar's Verdict 85256 / Divine Storm 53385 spenders.
when in_combat and knows(633) and self_hp_pct <= 20 and not has_aura(25771) and ready(633) -> cast 633 self
when in_combat and knows(85673) and self_hp_pct <= 50 and power(9) >= 3 and ready(85673) -> cast 85673 self
# After SimulationCraft's midnight Retribution list (cooldowns, then generators with the finishers called at 5 Holy Power or
# after the generators that are ready): Avenging Wrath, Execution Sentence, a spender at 5 Holy Power, Wake of Ashes, Divine
# Toll, Blade of Justice, a spender at 3 Holy Power, Judgment (Hammer of Wrath through its override), Crusader Strike.
# A spender is Divine Storm while the 12.1 class set's Divine Arbiter waits for it (aura_stacks(1296661) == 2: a Verdict
# consumed Divine Purpose) or with two or more enemies within its 8 yards, except while Divine Arbiter waits for a Verdict
# (aura_stacks(1296661) == 3) or Empyrean Legacy 387178 turns the next Verdict into a Divine Storm, else Templar's Verdict (Final
# Verdict through its override): SimulationCraft's midnight `ds_castable`.
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
when knows(31884) and ready(31884) and in_combat and victim and not has_aura(31884) and (not boss_reserve(31884)) -> cast 31884 self
# Execution Sentence and Divine Toll go into Avenging Wrath's window: under the wings, or while they are more than 25 s away or held for the next boss.
# Under the wings Divine Toll goes up to 4 Holy Power: its Hammers of Wrath and the three Divine Resonance repeats after it need the wings.
# Execution Sentence's hammer falls 10 s later on the enemy it was cast on, and not at all on one that died: it goes on the enemy with the most
# health left.
when knows(343527) and ready(343527) and in_combat and victim and healthiest_enemy(30) and (not knows(31884) or knows(458359) or has_aura(31884) or cd_remaining(31884) > 25000 or boss_reserve(31884)) -> cast 343527 healthiest_enemy(30)
# Hammer of Light 427453 (Templar): Wake of Ashes 255937 turns into it for 20 s (427441) and it costs 3 Holy Power, or none
# under Light's Deliverance 433732; it goes ahead of the 5 Holy Power spenders, as SimulationCraft casts it before Final Verdict.
when knows(255937) and ready(255937) and in_combat and victim and has_aura(427441) and (power(9) >= 3 or has_aura(433732)) -> cast 255937 victim
when knows(53385) and ready(53385) and in_combat and victim and power(9) >= 5 and (aura_stacks(1296661) == 2 or ((enemies_within(8) >= 2 or target_enemies_within(8) >= 3) and aura_stacks(1296661) != 3 and not has_aura(387178))) and affordable(53385) -> cast 53385
when knows(85256) and ready(85256) and in_combat and victim and power(9) >= 5 and affordable(85256) -> cast 85256 victim
when knows(255937) and ready(255937) and in_combat and victim and power(9) <= 2 and not has_aura(427441) -> cast 255937 victim
when knows(375576) and ready(375576) and in_combat and victim and (power(9) <= 2 or (has_aura(31884) and power(9) <= 4)) and (not knows(31884) or knows(458359) or has_aura(31884) or cd_remaining(31884) > 25000 or boss_reserve(31884)) -> cast 375576 victim
# Under the wings Judgment's button is Hammer of Wrath (1241410), ahead of Blade of Justice.
when knows(20271) and ready(20271) and in_combat and victim and has_aura(1241410) and power(9) <= 4 -> cast 20271 victim
when knows(184575) and ready(184575) and in_combat and victim and power(9) <= 3 -> cast 184575 victim
when knows(53385) and ready(53385) and in_combat and victim and (aura_stacks(1296661) == 2 or ((enemies_within(8) >= 2 or target_enemies_within(8) >= 3) and aura_stacks(1296661) != 3 and not has_aura(387178))) and affordable(53385) -> cast 53385
when knows(85256) and ready(85256) and in_combat and victim and affordable(85256) -> cast 85256 victim
when knows(184575) and ready(184575) and in_combat and victim -> cast 184575 victim
when knows(20271) and ready(20271) and in_combat and victim -> cast 20271 victim
when knows(255937) and ready(255937) and in_combat and victim and not has_aura(427441) -> cast 255937 victim
when knows(35395) and ready(35395) and in_combat and victim -> cast 35395 victim
