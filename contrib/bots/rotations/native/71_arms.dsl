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
# Stances and defensives as the +24 reference Arms (Rq8vjW6TXLaMwYPA#1) uses them: Defensive Stance 386208 while the tank draws
# a chained gather and no creature is in reach, Battle Stance 386164 back once three are in reach or the pack stacks
# and outside a gather; Defensive Stance also through a raid damage window (`raid_cooldown_window`) unless Die by the Sword
# 118038 is up, and no Battle Stance inside the window; Spell Reflection 23920 ahead of a hit of a quarter of its health
# (Feast of Misery, Razor Dive, Frozen Tempest, Echoing Maul: its presses follow the hits, 23 s apart at the closest), pressed
# as the first hit is about to land, so its 5 s also cover the hits that follow (Spoiled Supplies' waves 2.2 s apart: the
# reference presses it 1.0 to 2.0 s after the cast, the first wave lands at 1.1 s);
# Impending Victory 202168 at half health (once, 114.3 s).
# In a gather it is the stance of the walk: with three creatures in reach the Warrior is fighting the pack and takes Battle Stance.
when knows(386208) and ready(386208) and pull_gather == 1 and enemies_within(8) == 0 and not has_aura(386208) -> cast 386208 self
when knows(386208) and ready(386208) and in_combat and raid_cooldown_window and not has_aura(118038) and not has_aura(386208) -> cast 386208 self
# In a party of five Defensive Stance is worn for the damage the timeline has ahead (`stance_due`): the logged Arms change to it up to 3 s before a
# strike of 40 percent and more, or several of 20 (Earthquake, Primal Echo, Volatile Flames, Echoing Maul), and leave it when nothing follows.
when knows(386208) and ready(386208) and in_combat and group_members < 10 and stance_due(386208) and not has_aura(118038) and not has_aura(386208) -> cast 386208 self
# A hit already aimed at the warrior (a mark it carries): Spell Reflection as it is about to land.
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and marked_hit_pct(1200) >= 40 -> cast 23920 self
# Defensive Stance also while periodic damage on the warrior takes 60 percent or more of its health until it ends or is dispelled.
when knows(386208) and ready(386208) and in_combat and group_members < 10 and aura_loss_pct(0) >= 60 and not has_aura(386208) -> cast 386208 self
# Battle Stance waits when a raid damage hit lands within 7.5 s: the change would leave Defensive Stance recovering (6 s) at the hit.
# `raid_damage_ms` sees the hit until its cast begins, `party_hit_ms(60)` while the boss casts it.
when knows(386164) and ready(386164) and not has_aura(386164) and not raid_cooldown_window and not stance_due(386208) and (group_members < 10 or marked_hit_pct(5000) == 0) and (enemies_within(8) >= 3 or (pull_gather != 1 and pack_stacked(8, 60))) and aura_loss_pct(0) < 30 and (raid_damage_ms < 0 or raid_damage_ms > 7500) and (party_hit_ms(60) < 0 or party_hit_ms(60) > 7500) -> cast 386164 self
# A burst of throws that can be reflected (Spoiled Supplies: the hit turned back deals its whole damage to the boss) has the first call:
# the press comes as its first throw starts, and no other hit takes one that would leave it recovering (23 s) at the next burst. The
# reference has a press at five of its six bursts and reflects a throw with each.
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and reflectable_throw_ms >= 0 and reflectable_throw_ms <= 300 -> cast 23920 self
when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and projected_loss_pct(800) >= 10 and projected_loss_pct(5000) >= 25 and (reflectable_throw_ms < 0 or reflectable_throw_ms > 24000) and (random_hit_ms < 0 or random_hit_ms > 24000) -> cast 23920 self
when in_combat and victim and knows(202168) and ready(202168) and self_hp_pct <= 50 and affordable(202168) and not burner_first(30) -> cast 202168 victim
# step 2: 6673 Battle Shout
when knows(6673) and self_level >= 10 and ready(6673) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(6673)) and not weapon_imbued(6673) and not poison_class_up(6673) and not heal_not_needed(6673) and not dot_still_running(6673) -> cast 6673
# Battle Stance 386164 (lasts until cancelled): +3% critical strike chance and +3% critical damage of the Arms strikes;
# the reference Arms (Rq8vjW6TXLaMwYPA#1) holds it 90% of its first stand and leaves it only for Defensive Stance 386208.
when knows(386164) and not has_aura(386164) and not has_aura(386208) and ready(386164) -> cast 386164 self
# Cleave is a cone round the warrior's own reach (8 yd): the cast at a victim past it goes off and may strike nothing.
# Three or more enemies within 8 yd of the target: SimulationCraft midnight's slayer_aoe list in the order the +24
# reference Arms (Rq8vjW6TXLaMwYPA#1, route pulls 1-10) casts it: Cleave on every Rend-less pack first, Sweeping Strikes
# when it drops, Colossus Smash then Avatar then Bladestorm, Cleave on cooldown (its Fervor of Battle Slam is the only Slam:
# no hand-cast Slam or Heroic Strike in a pack), Execute on Sudden Death ahead of the Cleave on cooldown (each Sudden Death
# Execute unleashes Reap the Storm on the pack: the reference's Executes 21 a minute at its first stand, Reap the Storm 23%
# of its damage there), Overpower, Mortal Strike, the Execute that costs Rage last. Execute's phase is
# 35% with Massacre 281001. Unrelenting Onslaught 444780 cuts Bladestorm's cooldown by 5 s per Executioner stack on each
# Sudden Death Execute, so with it Bladestorm is not held for the next boss.
when knows(845) and knows(772) and ready(845) and in_combat and victim and affordable(845) and target_enemies_within(8) >= 3 and not target_aura(388539) and target_distance <= 8 -> cast 845 victim
# At a chained gather's stand (`pull_gather` 2) Sweeping Strikes is up before the pack reaches the Warrior: the reference presses
# it 1.6 to 10.6 s before its stands.
when knows(260708) and ready(260708) and not victim and pull_gather == 2 and not has_aura(260708) -> cast 260708
when knows(260708) and ready(260708) and in_combat and victim and target_enemies_within(8) >= 3 and not has_aura(260708) -> cast 260708
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and aura_stacks(52437) >= 2 and cd_remaining(167105) < 2000 and affordable(163201) -> cast 163201 victim
# Bladestorm strikes 8 yd round the warrior and Avatar and Colossus Smash go out for it: the three wait on the way to the pack until two
# thirds of the creatures round the target stand round the warrior too, as a target 10 yd away does not say that the pack is in reach.
# Avatar 107574 costs no global cooldown and goes out in the moment before Colossus Smash 167105, under the same conditions: the logs cast
# the two together, and an Avatar that waits for the debuff on its own target loses it when the target or the pack changes in between.
when knows(107574) and ready(107574) and knows(167105) and ready(167105) and in_combat and not burst_waits(107574) and not burst_waits(167105) and pack_stacked(8, 70) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_distance <= 5 and target_enemies_within(8) >= 3 and not has_aura(107574) and (not boss_reserve(107574)) -> cast 107574 self
when knows(167105) and ready(167105) and in_combat and not burst_waits(167105) and (cd_remaining(107574) > 0 or not burst_waits(107574)) and pack_stacked(8, 70) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_enemies_within(8) >= 3 -> cast 167105 victim
when knows(262161) and ready(262161) and in_combat and not burst_waits(262161) and victim and target_enemies_within(8) >= 3 -> cast 262161 victim
when knows(107574) and ready(107574) and in_combat and not burst_waits(107574) and pack_stacked(8, 70) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_distance <= 10 and target_enemies_within(8) >= 3 and not has_aura(107574) and (target_aura(208086) or (cd_remaining(167105) > 10000 and target_enemies_within(8) >= 8) or (not knows(167105) and not knows(262161))) and (not boss_reserve(107574)) -> cast 107574 self
when knows(228920) and ready(228920) and in_combat and victim and target_enemies_within(8) >= 3 and target_aura(208086) and (not boss_reserve(228920)) -> cast 228920 victim
when knows(845) and ready(845) and in_combat and victim and affordable(845) and target_enemies_within(8) >= 3 and aura_stacks(334783) >= 3 and target_distance <= 8 -> cast 845 victim
when knows(227847) and ready(227847) and in_combat and not burst_waits(227847) and pack_stacked(8, 70) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_distance <= 10 and target_enemies_within(8) >= 3 and (target_aura(208086) or has_aura(107574) or (not knows(167105) and not knows(262161)) or cd_remaining(167105) > 10000) and (knows(444780) or not boss_reserve(227847)) -> cast 227847 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and aura_stacks(52437) >= 2 and affordable(163201) -> cast 163201 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and has_aura(52437) and affordable(163201) -> cast 163201 victim
when knows(845) and ready(845) and in_combat and victim and affordable(845) and target_enemies_within(8) >= 3 and target_distance <= 8 -> cast 845 victim
when knows(7384) and ready(7384) and in_combat and victim and target_enemies_within(8) >= 3 and knows(262150) and charges(7384) >= 2 -> cast 7384 victim
when knows(7384) and ready(7384) and in_combat and victim and target_enemies_within(8) >= 3 and knows(262150) -> cast 7384 victim
# Mortal Strike ahead of the Executes that cost Rage: an Execute without Sudden Death unleashes no Reap the Storm on the pack.
when knows(12294) and ready(12294) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(12294) -> cast 12294 victim
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(163201) -> cast 163201 victim
# A pack enemy in melee reach inside Execute's phase when the target is not: the stand's creatures fall below 35% at
# different times, and the reference Arms Executes 14.2 a minute in its first stand's 15 s against ours 9.5 on the target alone.
when knows(163201) and ready(163201) and in_combat and victim and target_enemies_within(8) >= 3 and affordable(163201) and first(nearby_enemies, distance <= 0 and (hp_pct < 20 or (knows(281001) and hp_pct < 35))) -> cast 163201 first(nearby_enemies, distance <= 0 and (hp_pct < 20 or (knows(281001) and hp_pct < 35)))
when knows(7384) and ready(7384) and in_combat and victim and target_enemies_within(8) >= 3 -> cast 7384 victim
# Single target after SimulationCraft's midnight slayer_st / slayer_execute lists: Sweeping Strikes on two or more targets,
# Avatar, Execute at two Sudden Death 52437 stacks, Colossus Smash, Bladestorm inside Colossus Smash 208086 or Avatar,
# Mortal Strike, Execute on Sudden Death or in the execute phase, the upgraded Slam (Master of Warfare 1269391: Heroic
# Strike) with the Rage Mortal Strike does not need, Overpower, then Slam. SimulationCraft puts Heroic Strike above Mortal
# Strike; here the upgrade is up after nearly every melee ability, so at that place it spends the Rage Mortal Strike needs.
# Ravager 228920 and Demolish 436358 when talented.
when knows(260708) and ready(260708) and in_combat and target_enemies_within(8) >= 2 -> cast 260708
# Rend 388539 through Cleave (Cleave inflicts Rend on every target hit when Rend is known), SimulationCraft's slayer_st
# `cleave,if=dot.rend_dot.remains<=gcd|cooldown.colossus_smash.remains<2&dot.rend_dot.remains<=10`; Rend itself without Cleave.
when knows(845) and knows(772) and ready(845) and in_combat and victim and affordable(845) and victim_takes_area and (target_aura_remaining(388539) <= 1500 or (cd_remaining(167105) < 2000 and target_aura_remaining(388539) <= 10000)) and target_distance <= 8 -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 1500 -> cast 772 victim
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
# Below, the target stands alone or with one other: outside a boss fight the three cooldowns are not spent on a creature met on the way to
# a pack, they wait until a third of the creatures within 40 yd stand round the warrior.
# Colossus Smash 167105, Avatar 107574 and Bladestorm 227847 wait for the chained gather's pack to stack (`pack_stacked(8, 70)`:
# 70 percent of the creatures fighting the party within 8 yd of the tank or of the target, or the stand's end), all
# three on one condition so that they fall together, and all three stay ready in a small fight with a far larger stand seconds
# away or in a fight's last seconds (`burst_waits`): the reference
# Arms casts them in that order 4.6-5.5 s into its first stand, into 17 creatures (Rq8vjW6TXLaMwYPA#1, +24).
# Avatar goes inside Colossus Smash 208086, on a pack and on one target: the logged Arms press both within half a second. Colossus Smash
# waits with an Avatar that is ready and waits for the stand; in a pack of eight and more an Avatar that missed it (the target died or changed) does not wait more than 10 s for the next. Bladestorm in a pack
# goes inside either, unless the next Colossus Smash is more than 10 s away (three in four of the logged ones are inside Colossus Smash).
when knows(107574) and ready(107574) and in_combat and not burst_waits(107574) and pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)) and victim and target_distance <= 10 and not has_aura(107574) and (target_aura(208086) or (cd_remaining(167105) > 10000 and target_enemies_within(8) >= 8) or (not knows(167105) and not knows(262161))) and (not boss_reserve(107574)) -> cast 107574 self
when knows(228920) and ready(228920) and in_combat and victim and (not boss_reserve(228920)) -> cast 228920 victim
when knows(163201) and ready(163201) and in_combat and victim and aura_stacks(52437) >= 2 and affordable(163201) -> cast 163201 victim
when knows(167105) and ready(167105) and in_combat and not burst_waits(167105) and (cd_remaining(107574) > 0 or not burst_waits(107574)) and pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)) and victim -> cast 167105 victim
when knows(262161) and ready(262161) and in_combat and not burst_waits(262161) and victim -> cast 262161 victim
when knows(436358) and ready(436358) and in_combat and victim and target_aura(208086) -> cast 436358 victim
# In the execute phase SimulationCraft's slayer_execute order: Heroic Strike ahead of Bladestorm, Mortal Strike and Execute (it
# starts Master of Warfare's and Heroic Might's damage bonuses), and Overpower ahead of an Execute with 40 Rage or less.
# An Execute goes just ahead of a ready Bladestorm that has no Imminent Demise 445606 to strike once more with. Master of Warfare's
# Heroic Strike 1269391 needs no Rage in reserve and goes ahead of Mortal Strike, and so does Overpower at two stacks of Opportunist
# 456120 (slayer_st); in the execute phase the Mortal Strike with two stacks of Executioner's Precision 386633 goes ahead of it.
when knows(1464) and ready(1464) and in_combat and victim and has_aura(1269391) and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(1464) -> cast 1464 victim
when knows(163201) and ready(163201) and in_combat and victim and target_distance <= 8 and ready(227847) and aura_stacks(445606) < 1 and (has_aura(52437) or target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(163201) -> cast 163201 victim
when knows(227847) and ready(227847) and in_combat and not burst_waits(227847) and pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_distance <= 10 and (target_aura(208086) or has_aura(107574)) and (knows(444780) or not boss_reserve(227847)) -> cast 227847 victim
when knows(1464) and ready(1464) and in_combat and victim and has_aura(1269391) and affordable(1464) -> cast 1464 victim
when knows(12294) and ready(12294) and in_combat and victim and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and aura_stacks(386633) >= 2 and affordable(12294) -> cast 12294 victim
when knows(7384) and ready(7384) and in_combat and victim and aura_stacks(456120) >= 2 -> cast 7384 victim
when knows(12294) and ready(12294) and in_combat and victim and not (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(12294) -> cast 12294 victim
when knows(163201) and ready(163201) and in_combat and victim and (has_aura(52437) or (power(1) > 40 and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)))) and affordable(163201) -> cast 163201 victim
when knows(7384) and ready(7384) and in_combat and victim -> cast 7384 victim
when knows(163201) and ready(163201) and in_combat and victim and (target_hp_pct < 20 or (knows(281001) and target_hp_pct < 35)) and affordable(163201) -> cast 163201 victim
# slayer_st `cleave,if=active_enemies=2|dot.rend_dot.remains<=5` after Overpower; Rend alone when Cleave is not talented.
when knows(845) and ready(845) and in_combat and affordable(845) and victim_takes_area and (target_enemies_within(8) >= 2 or (knows(772) and target_aura_remaining(388539) <= 5000)) and target_distance <= 8 -> cast 845 victim
when knows(772) and not knows(845) and ready(772) and in_combat and victim and affordable(772) and target_aura_remaining(388539) <= 5000 -> cast 772 victim
# Whirlwind 1680 is Cleave for a warrior who knows it: like Cleave it strikes from where the warrior stands.
when knows(1680) and ready(1680) and in_combat and affordable(1680) and target_enemies_within(8) >= 3 and target_distance <= 8 -> cast 1680
when knows(227847) and ready(227847) and in_combat and not burst_waits(227847) and pack_stacked(8, 70) and (encounter_in_progress or enemies_within(8) * 3 >= enemies_within(40)) and enemies_within(8) * 3 >= target_enemies_within(8) * 2 and victim and target_distance <= 10 and target_enemies_within(8) >= 2 and (knows(444780) or not boss_reserve(227847)) -> cast 227847 victim
when knows(1464) and ready(1464) and in_combat and victim and power(1) >= 50 and affordable(1464) -> cast 1464 victim
