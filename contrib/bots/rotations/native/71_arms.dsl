strategy native
spec 71
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/prekey_potion.dsl
include _shared/trinkets.dsl
include _shared/leaving_warrior.dsl
# Bladestorm ends a root and stands off the next one.
when held_in_strike and knows(227847) and ready(227847) and victim -> cast 227847 victim

# Item 1033: Rallying Cry when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 97462
# Rallying Cry is a raid cooldown the controller plans into an encounter's raid damage windows (the warrior is an agent of the plan).
include _kits/group_cd_assigned.dsl 97462
include _kits/group_cd_raid.dsl 97462 70 5
# step 0: 6552 Pummel
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
# Ranged opener and gap closer: Charge 100 (SpellRange 95: 8-25 yd, off the global cooldown),
# the SimulationCraft/Hekili `charge,if=time<=0.5|movement.distance>8`; no in_combat gate, so it is the pull.
# In combat a Double Time 103827 build (2 charges) spends Charge only with both charges banked: one gap closer per
# recharge, the per-player spacing retail warriors keep on Nek'zali (a charge per target swap, 30-60 s apart).
when victim and knows(100) and target_distance > 8 and target_distance <= 25 and ready(100) and (not in_combat or not knows(103827) or charges(100) >= 2) -> cast 100 victim
include _kits/reflect_cast.dsl 23920
include _kits/kick.dsl 6552 7
# step 1: 184364 Enraged Regeneration
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 184364 10
# Die by the Sword 118038 on the bot's own deadly projection (Rq8vjW6TXLaMwYPA#1 Arms casts it 7 times, beside Rallying Cry 12).
include _kits/defend_deadly.dsl 118038 10
# Die by the Sword at the start of periodic damage that nobody will dispel and that would leave a quarter of the health or less at
# its end (Glacial Torment 1235549, 16 s): the reference Arms casts it 1.3 to 3.5 s after the Torment that runs its time.
when in_combat and knows(118038) and ready(118038) and group_members < 10 and not has_aura(118038) and aura_lowest_pct <= 25 and not defensive_held -> cast 118038 self
# On a party-wide hit on its way (two or more members other than the tank projected to lose 20 percent within 4 s: Feast of
# Misery's ticks), in a party: Rallying Cry once two members are at 70 percent or less, one group cooldown per window; Die by
# the Sword when the warrior is projected to lose 25 percent within 3 s. The reference Arms (Rq8vjW6TXLaMwYPA#1, +24) casts
# Die by the Sword at two of the four Feast of Misery casts (40.4 s, 160.3 s) and Rallying Cry 7 times.
when in_combat and knows(97462) and ready(97462) and group_members < 10 and not group_cooldown_claimed and count(party_members, alive and hp_pct <= 70) >= 2 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 -> cast 97462
when in_combat and knows(118038) and ready(118038) and group_members < 10 and not has_aura(118038) and projected_loss_pct(3000) >= 25 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and not defensive_held -> cast 118038 self
include _kits/defend_hp.dsl 184364 10 35
# Battle Stance 386164 is the stance of the Arms Warrior; Defensive Stance 386208 takes a tenth of its damage and the critical strikes of
# the other. In a party of five it is worn for the damage ahead that would leave the warrior near death without it (`stance_due`), and Battle
# Stance is back as soon as that is over. In a raid it goes with a raid damage window (`raid_cooldown_window`) unless Die by the Sword
# 118038 is up, and no Battle Stance inside the window. Spell Reflection 23920 goes ahead of a hit of a quarter of its health
# (Feast of Misery, Razor Dive, Frozen Tempest, Echoing Maul: its presses follow the hits, 23 s apart at the closest), pressed
# as the first hit is about to land, so its 5 s also cover the hits that follow (Spoiled Supplies' waves 2.2 s apart: the
# reference presses it 1.0 to 2.0 s after the cast, the first wave lands at 1.1 s);
# Impending Victory 202168 at half health (once, 114.3 s).
when knows(386208) and ready(386208) and in_combat and group_members >= 10 and raid_cooldown_window and not has_aura(118038) and not has_aura(386208) -> cast 386208 self
when knows(386208) and ready(386208) and in_combat and group_members < 10 and stance_due(386208) and not has_aura(118038) and not has_aura(386208) -> cast 386208 self
# A hit already aimed at the warrior (a mark it carries): Spell Reflection as it is about to land.
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and marked_hit_pct(1200) >= 40 -> cast 23920 self
when knows(386164) and ready(386164) and not has_aura(386164) and group_members < 10 and not stance_due(386208) -> cast 386164 self
# In a raid Battle Stance waits when a raid damage hit lands within 7.5 s: the change would leave Defensive Stance recovering (6 s) at the hit.
# `raid_damage_ms` sees the hit until its cast begins, `party_hit_ms(60)` while the boss casts it.
when knows(386164) and ready(386164) and not has_aura(386164) and group_members >= 10 and not raid_cooldown_window and not stance_due(386208) and marked_hit_pct(5000) == 0 and (enemies_within(8) >= 3 or (pull_gather != 1 and pack_stacked(8, 60))) and aura_loss_pct(0) < 30 and (raid_damage_ms < 0 or raid_damage_ms > 7500) and (party_hit_ms(60) < 0 or party_hit_ms(60) > 7500) -> cast 386164 self
# A burst of throws that can be reflected (Spoiled Supplies: the hit turned back deals its whole damage to the boss) has the first call:
# the press comes as its first throw starts, and no other hit takes one that would leave it recovering (23 s) at the next burst. The
# reference has a press at five of its six bursts and reflects a throw with each.
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and reflectable_throw_ms >= 0 and reflectable_throw_ms <= 300 -> cast 23920 self
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and projected_loss_pct(800) >= 10 and projected_loss_pct(5000) >= 25 and (reflectable_throw_ms < 0 or reflectable_throw_ms > 24000) and (random_hit_ms < 0 or random_hit_ms > 24000) -> cast 23920 self
when in_combat and victim and knows(202168) and ready(202168) and self_hp_pct <= 50 and affordable(202168) and not burner_first(30) -> cast 202168 victim
# step 2: 6673 Battle Shout
when knows(6673) and self_level >= 10 and ready(6673) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(6673)) and not weapon_imbued(6673) and not poison_class_up(6673) and not heal_not_needed(6673) and not dot_still_running(6673) -> cast 6673
# Battle Stance 386164 (lasts until cancelled): +3% critical strike chance and +3% critical damage of the Arms strikes.
when knows(386164) and not has_aura(386164) and not has_aura(386208) and ready(386164) -> cast 386164 self
# Cleave is a cone round the warrior's own reach (8 yd): the cast at a victim past it goes off and may strike nothing.
# Three or more enemies within 8 yd of the target: the Wowhead guide's Slayer list for several targets, line by line: Sweeping Strikes on
# cooldown (its stacks add up), Cleave early for Rend, Avatar, Colossus Smash, Cleave at three stacks of Collateral Damage, Bladestorm,
# Execute at two stacks of Sudden Death, Cleave, Overpower at two charges, Execute on Sudden Death, Overpower, Execute, Mortal Strike, Slam.
# Execute's phase is 35 percent with Massacre 281001.
# At a chained gather's stand (`pull_gather` 2) Sweeping Strikes is up before the pack reaches the Warrior.
when knows(260708) and ready(260708) and not victim and pull_gather == 2 and not has_aura(260708) -> cast 260708
when knows(260708) and ready(260708) and in_combat and victim and target_enemies_within(8) >= 3 -> cast 260708
when knows(845) and knows(772) and ready(845) and in_combat and victim and affordable(845) and target_enemies_within(8) >= 3 and not target_aura(388539) and target_distance <= 8 -> cast 845 victim
# Colossus Smash gives a use of Sudden Death (Tactical Edge 1261051): at two stacks one is spent before it.
when knows(163201) and knows(1261051) and ready(163201) and in_combat and victim and aura_stacks(52437) >= 2 and knows(167105) and cd_remaining(167105) < 2000 and affordable(163201) -> cast 163201 victim
# The cooldowns strike or mark 8 yd round the warrior, so the first of them waits until the drawn pack is stacked and two thirds of the
# creatures round the target stand round the warrior too. Once Avatar or Colossus Smash is up nothing but that reach holds the others.
# Avatar 107574 costs no global cooldown and goes out in the moment before Colossus Smash 167105; it waits for one that is back within 9 s.
# The three are aligned: one that is ready waits for another that is back within a tenth of its own cooldown (Wowhead, "Aligning Cooldowns":
# a delay up to 10 to 15 percent of the cooldown): Bladestorm and Avatar 9 s, Colossus Smash 5 s. Each is kept as long for an encounter boss
# whose fight is about to begin (`boss_near`), and opens it with the raid haste. Avatar stays out of the
# last seconds of a pack before a gather that begins sooner than it would be back (`burst_waits`).
when knows(107574) and ready(107574) and in_combat and not boss_near(107574) and (encounter_in_progress or not burst_waits(107574)) and victim and target_enemies_within(8) >= 3 and (has_aura(107574) or target_aura(208086) or pack_stacked(8, 70)) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and target_distance <= 5 and not has_aura(107574) and (ready(167105) or target_aura(208086) or cd_remaining(167105) > 9000 or (not knows(167105) and not knows(262161))) -> cast 107574 self
when knows(228920) and ready(228920) and in_combat and victim and target_enemies_within(8) >= 3 -> cast 228920 victim
when knows(167105) and ready(167105) and in_combat and not boss_near(167105) and victim and target_enemies_within(8) >= 3 and (has_aura(107574) or target_aura(208086) or pack_stacked(8, 70)) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and not (knows(107574) and cd_remaining(107574) > 0 and cd_remaining(107574) <= 5000) -> cast 167105 victim
when knows(262161) and ready(262161) and in_combat and victim and target_enemies_within(8) >= 3 -> cast 262161 victim
when knows(845) and ready(845) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(845) and aura_stacks(334783) >= 3 and target_distance <= 8 -> cast 845 victim
when knows(227847) and ready(227847) and in_combat and not boss_near(227847) and victim and target_enemies_within(8) >= 3 and (has_aura(107574) or target_aura(208086) or pack_stacked(8, 70)) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and target_distance <= 10 and not (knows(107574) and cd_remaining(107574) > 0 and cd_remaining(107574) <= 9000) and not (knows(167105) and cd_remaining(167105) > 0 and cd_remaining(167105) <= 9000) -> cast 227847 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and aura_stacks(52437) >= 2 and affordable(163201) -> cast 163201 victim
when knows(845) and ready(845) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(845) and target_distance <= 8 -> cast 845 victim
when knows(7384) and ready(7384) and in_combat and victim and target_enemies_within(8) >= 3 and charges(7384) >= 2 -> cast 7384 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and has_aura(52437) and affordable(163201) -> cast 163201 victim
when knows(7384) and ready(7384) and in_combat and victim and target_enemies_within(8) >= 3 -> cast 7384 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(163201) -> cast 163201 victim
# A pack enemy in melee reach inside Execute's phase when the target is not.
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(163201) and first(nearby_enemies, distance <= 0 and (hp_pct < 20 or (knows(281001) and hp_pct < 35))) -> cast 163201 first(nearby_enemies, distance <= 0 and (hp_pct < 20 or (knows(281001) and hp_pct < 35)))
when knows(12294) and ready(12294) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(12294) -> cast 12294 victim
when knows(1464) and ready(1464) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(1464) -> cast 1464 victim
# One or two targets: the Wowhead guide's Slayer list for one target and its execute phase. Sweeping Strikes on two targets.
when knows(260708) and ready(260708) and in_combat and target_enemies_within(8) >= 2 -> cast 260708
# Rend 388539 through Cleave (Cleave inflicts Rend on every target hit when Rend is known) with Colossus Smash ready; Rend itself without Cleave.
when knows(845) and knows(772) and ready(845) and in_combat and victim and affordable(845) and victim_takes_area and (target_aura_remaining(388539) <= 1500 or (cd_remaining(167105) < 2000 and target_aura_remaining(388539) <= 10000)) and target_distance <= 8 -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 1500 -> cast 772 victim
# Avatar, Colossus Smash and Bladestorm go out on cooldown. On one or two creatures outside a boss fight the first of them waits for a larger
# fight that begins before it would be back (`burst_waits`: the guide delays a cooldown only to strike several targets with it), and for the
# rest of a pack that is still being drawn.
# Avatar is pressed with Colossus Smash or while it lasts: both come back at about one and two times the same interval, so a wait of one keeps them together.
when knows(107574) and ready(107574) and in_combat and not boss_near(107574) and (encounter_in_progress or not burst_waits(107574)) and (has_aura(107574) or target_aura(208086) or (pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)))) and victim and target_distance <= 10 and not has_aura(107574) and (ready(167105) or target_aura(208086) or (not knows(167105) and not knows(262161))) -> cast 107574 self
when knows(228920) and ready(228920) and in_combat and victim -> cast 228920 victim
when knows(167105) and ready(167105) and in_combat and not boss_near(167105) and (encounter_in_progress or target_enemies_within(8) >= 3 or has_aura(107574) or target_aura(208086) or not burst_waits(167105)) and (has_aura(107574) or target_aura(208086) or (pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)))) and enemies_within(8) >= 1 and victim and not (knows(107574) and cd_remaining(107574) > 0 and cd_remaining(107574) <= 5000) -> cast 167105 victim
when knows(262161) and ready(262161) and in_combat and victim -> cast 262161 victim
when knows(436358) and ready(436358) and in_combat and victim and target_aura(208086) -> cast 436358 victim
# The execute phase: Heroic Strike ahead of Bladestorm.
when knows(1464) and ready(1464) and in_combat and victim and has_aura(1269391) and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(1464) -> cast 1464 victim
when knows(163201) and ready(163201) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and aura_stacks(52437) >= 2 and affordable(163201) -> cast 163201 victim
# Each Sudden Death Execute gives the next Bladestorm one more strike (Imminent Demise 445606, up to three).
when knows(163201) and ready(163201) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and target_distance <= 8 and ready(227847) and target_aura(208086) and aura_stacks(445606) < 3 and has_aura(52437) and affordable(163201) -> cast 163201 victim
# On one or two targets Bladestorm goes with Colossus Smash or Avatar; in the execute phase also while Colossus Smash is over 25 s away.
when knows(227847) and ready(227847) and in_combat and not boss_near(227847) and (target_aura(208086) or has_aura(107574) or ((not knows(167105) or (cd_remaining(167105) > 25000 and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)))) and (encounter_in_progress or (not burst_waits(227847) and enemies_within(8) * 3 >= enemies_within(40))) and pack_stacked(8, 70))) and enemies_within(8) >= 1 and victim and target_distance <= 10 and not (knows(107574) and cd_remaining(107574) > 0 and cd_remaining(107574) <= 9000) and not (knows(167105) and cd_remaining(167105) > 0 and cd_remaining(167105) <= 9000) -> cast 227847 victim
when knows(1464) and ready(1464) and in_combat and victim and has_aura(1269391) and affordable(1464) -> cast 1464 victim
# Mortal Strike at two stacks of Executioner's Precision 386633 in the execute phase.
when knows(12294) and ready(12294) and in_combat and victim and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and aura_stacks(386633) >= 2 and affordable(12294) -> cast 12294 victim
# On two targets Cleave at three stacks of Collateral Damage 334783: ahead of Mortal Strike, in the execute phase behind Execute.
when knows(845) and ready(845) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and target_enemies_within(8) >= 2 and aura_stacks(334783) >= 3 and affordable(845) and target_distance <= 8 -> cast 845 victim
when knows(12294) and ready(12294) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(12294) -> cast 12294 victim
when knows(163201) and ready(163201) and in_combat and victim and (has_aura(52437) or (power(1) > 40 and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)))) and affordable(163201) -> cast 163201 victim
when knows(845) and ready(845) and in_combat and victim and target_enemies_within(8) >= 2 and aura_stacks(334783) >= 3 and affordable(845) and target_distance <= 8 -> cast 845 victim
when knows(7384) and ready(7384) and in_combat and victim -> cast 7384 victim
when knows(163201) and ready(163201) and in_combat and victim and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(163201) -> cast 163201 victim
# Cleave for Rend after Overpower; Rend alone when Cleave is not talented.
when knows(845) and ready(845) and in_combat and affordable(845) and victim_takes_area and (target_enemies_within(8) >= 2 or (knows(772) and target_aura_remaining(388539) <= 5000)) and target_distance <= 8 -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 5000 -> cast 772 victim
# Whirlwind 1680 is Cleave for a warrior who knows it: like Cleave it strikes from where the warrior stands.
when knows(1680) and ready(1680) and in_combat and affordable(1680) and target_enemies_within(8) >= 3 and target_distance <= 8 -> cast 1680
when knows(1464) and ready(1464) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(1464) -> cast 1464 victim
