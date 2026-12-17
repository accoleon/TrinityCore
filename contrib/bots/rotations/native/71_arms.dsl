strategy native
spec 71
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_warrior.dsl

# Item 1033: Rallying Cry when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
when knows(97462) and ready(97462) and deadly_count >= group_cooldown_members and not group_cooldown_claimed -> cast 97462
# step 0: 6552 Pummel
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
when in_combat and role == tank and untaunted_enemy and ready(taunt) -> cast taunt untaunted
# Ranged opener and gap closer: Charge 100 (SpellRange 95: 8-25 yd, off the global cooldown),
# the SimulationCraft/Hekili `charge,if=time<=0.5|movement.distance>8`; no in_combat gate, so it is the pull.
# In combat a Double Time 103827 build (2 charges) spends Charge only with both charges banked: one gap closer per
# recharge, the per-player spacing retail warriors keep on Nek'zali (a charge per target swap, 30-60 s apart).
when victim and knows(100) and target_distance > 8 and target_distance <= 25 and ready(100) and (not in_combat or not knows(103827) or charges(100) >= 2) -> cast 100 victim
when knows(6552) and self_level >= 7 and ready(6552) and victim and in_combat and interruptible_caster -> cast 6552 victim
# step 1: 184364 Enraged Regeneration
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(184364) and self_level >= 10 and ready(184364) and in_combat and self_deadly and not has_aura(184364) -> cast 184364 self
when knows(184364) and self_level >= 10 and ready(184364) and in_combat and self_hp_pct <= 35 -> cast 184364 self
# step 2: 6673 Battle Shout
when knows(6673) and self_level >= 10 and ready(6673) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(6673)) and not weapon_imbued(6673) and not poison_class_up(6673) and not heal_not_needed(6673) and not dot_still_running(6673) -> cast 6673
# Single target after SimulationCraft's midnight slayer_st / slayer_execute lists: Sweeping Strikes on two or more targets,
# Avatar, Execute at two Sudden Death 52437 stacks, Colossus Smash, Bladestorm inside Colossus Smash 208086 or Avatar,
# Mortal Strike, Execute on Sudden Death or in the execute phase, the upgraded Slam (Master of Warfare 1269391: Heroic
# Strike) with the Rage Mortal Strike does not need, Overpower, then Slam. SimulationCraft puts Heroic Strike above Mortal
# Strike; here the upgrade is up after nearly every melee ability, so at that place it spends the Rage Mortal Strike needs.
# Ravager 228920 and Demolish 436358 when talented.
when knows(260708) and ready(260708) and in_combat and target_enemies_within(8) >= 2 -> cast 260708
# Rend 388539 through Cleave (Cleave inflicts Rend on every target hit when Rend is known), SimulationCraft's slayer_st
# `cleave,if=dot.rend_dot.remains<=gcd|cooldown.colossus_smash.remains<2&dot.rend_dot.remains<=10`; Rend itself without Cleave.
when knows(845) and knows(772) and ready(845) and in_combat and victim and affordable(845) and (target_aura_remaining(388539) <= 1500 or (cd_remaining(167105) < 2000 and target_aura_remaining(388539) <= 10000)) -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 1500 -> cast 772 victim
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
when knows(107574) and ready(107574) and in_combat and victim and not has_aura(107574) and (not boss_reserve(107574)) -> cast 107574 self
when knows(228920) and ready(228920) and in_combat and victim and (not boss_reserve(228920)) -> cast 228920 victim
when knows(163201) and ready(163201) and in_combat and victim and aura_stacks(52437) >= 2 and affordable(163201) -> cast 163201 victim
when knows(167105) and ready(167105) and in_combat and victim -> cast 167105 victim
when knows(262161) and ready(262161) and in_combat and victim -> cast 262161 victim
when knows(436358) and ready(436358) and in_combat and victim and target_aura(208086) -> cast 436358 victim
when knows(227847) and ready(227847) and in_combat and victim and (target_aura(208086) or has_aura(107574)) and (not boss_reserve(227847)) -> cast 227847 victim
when knows(12294) and ready(12294) and in_combat and victim and target_hp_pct < 20 and aura_stacks(386633) >= 2 and affordable(12294) -> cast 12294 victim
when knows(12294) and ready(12294) and in_combat and victim and target_hp_pct >= 20 and affordable(12294) -> cast 12294 victim
when knows(163201) and ready(163201) and in_combat and victim and (has_aura(52437) or target_hp_pct < 20) and affordable(163201) -> cast 163201 victim
when knows(1464) and ready(1464) and in_combat and victim and has_aura(1269391) and power(1) >= 50 and affordable(1464) -> cast 1464 victim
when knows(7384) and ready(7384) and in_combat and victim -> cast 7384 victim
# slayer_st `cleave,if=active_enemies=2|dot.rend_dot.remains<=5` after Overpower; Rend alone when Cleave is not talented.
when knows(845) and ready(845) and in_combat and affordable(845) and (target_enemies_within(8) >= 2 or (knows(772) and target_aura_remaining(388539) <= 5000)) -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 5000 -> cast 772 victim
when knows(1680) and ready(1680) and in_combat and affordable(1680) and target_enemies_within(8) >= 3 -> cast 1680
when knows(227847) and ready(227847) and in_combat and victim and target_enemies_within(8) >= 2 and (not boss_reserve(227847)) -> cast 227847 victim
when knows(1464) and ready(1464) and in_combat and victim and power(1) >= 50 and affordable(1464) -> cast 1464 victim
when knows(57755) and ready(57755) and in_combat and not own_aura_up(57755) and not weapon_imbued(57755) and not poison_class_up(57755) and not heal_not_needed(57755) and not dot_still_running(57755) -> cast 57755
