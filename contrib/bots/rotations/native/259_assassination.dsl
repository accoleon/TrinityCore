strategy native
spec 259
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
# The trinket and the damage potion go out with Deathmark 360194 on the target, always; a rogue without it uses both on bosses.
when in_combat and is_in_instance and victim and (target_aura_remaining(360194) > 0 or (not knows(360194) and boss_fight)) and carries(damage_potion) > 0 -> use_item damage_potion
when in_combat and victim and (target_aura_remaining(360194) > 0 or (not knows(360194) and boss_fight)) -> use_trinket
include _shared/leaving_rogue.dsl
# Cloak of Shadows ends a magic root.
include _kits/break_root.dsl 31224

# Kick 1766
include _kits/kick.dsl 1766 6
# Defensives on the bot's own deadly projection, ahead of the health threshold: Feint 1966 first (it comes back in 15 s), then Cloak of Shadows
# 31224 (a magic leech is not dodged), then Evasion 5277. Feint lasts 6 s: a projection ahead of a declared hit at random members leaves it for
# that hit's mark.
when knows(1966) and self_level >= 10 and ready(1966) and in_combat and self_deadly and not has_aura(1966) and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966 self
include _kits/defend_deadly.dsl 31224 58
include _kits/defend_deadly.dsl 5277 21
include _kits/defend_hp.dsl 5277 21 35
# Cloak of Shadows takes a magic debuff that would cost 60 percent or more of the rogue's health off it at once, one application fewer for the
# healer's cure (`BotDispelPlan::Config::SelfCureLossPct`). Held for a raid damage window that needs it.
when in_combat and knows(31224) and ready(31224) and aura_loss_pct(1) >= 60 and not defensive_held -> cast 31224
# Crimson Vial 185311 on a hurt rogue, and against periodic damage nobody will dispel that would leave a quarter of the health or less.
when (knows(185311) and ready(185311) and not has_aura(185311) and ((in_combat and self_hp_pct <= 60) or (group_members < 10 and aura_loss_pct(0) > 0 and aura_lowest_pct <= 25)) and affordable(185311)) and not burner_first(10) -> cast 185311 self
# A hit already aimed at the rogue (a mark it carries): Feint as it is about to land, Cloak of Shadows and then Evasion (a physical hit) when
# Feint is not back. The two rows below leave Feint alone while it would run out before the next hit at members picked at random.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and marked_hit_pct(1500) >= 40 -> cast 1966
when in_combat and knows(31224) and ready(31224) and not has_aura(1966) and marked_hit_pct(900) >= 60 -> cast 31224
when in_combat and knows(5277) and ready(5277) and not has_aura(1966) and not has_aura(31224) and marked_physical_pct(700) >= 60 -> cast 5277
# Feint while the tank draws a chained gather and creatures attack the rogue, or on a hurt rogue.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and ((pull_gather == 1 and attackers >= 2) or self_hp_pct <= 50) and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966
# Feint on a party-wide hit that lands on the rogue, as the first of its hits is about to land, so that its 6 s cover those that follow.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and group_members < 10 and projected_loss_pct(1200) >= 10 and projected_loss_pct(3000) >= 20 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966
# Shiv 5938 on an enraged enemy in melee reach: it removes the enrage.
include _kits/soothe_enrage.dsl 5938
# The weapon poisons, applied out of combat only (they last an hour). One lethal and one non-lethal poison, two of each with Dragon-Tempered
# Blades 381801: Deadly Poison 2823 and Amplifying Poison 381664, then Wound Poison 8679 and Instant Poison 315584 for a rogue without them;
# Atrophic Poison 381637 and Crippling Poison 3408, then Numbing Poison 5761.
when knows(2823) and self_level >= 13 and ready(2823) and not in_combat and not own_aura_up(2823) and (knows(381801) or not poison_class_up(2823)) -> cast 2823
when knows(381664) and self_level >= 10 and ready(381664) and not in_combat and not own_aura_up(381664) and (knows(381801) or not poison_class_up(381664)) -> cast 381664
when knows(8679) and self_level >= 23 and ready(8679) and not in_combat and not own_aura_up(8679) and not poison_class_up(8679) -> cast 8679
when knows(315584) and self_level >= 10 and ready(315584) and not in_combat and not own_aura_up(315584) and not poison_class_up(315584) -> cast 315584
when knows(381637) and self_level >= 10 and ready(381637) and not in_combat and not own_aura_up(381637) and (knows(381801) or not poison_class_up(381637)) -> cast 381637
when knows(3408) and self_level >= 10 and ready(3408) and not in_combat and not own_aura_up(3408) and (knows(381801) or not poison_class_up(3408)) -> cast 3408
when knows(5761) and self_level >= 54 and ready(5761) and not in_combat and not own_aura_up(5761) and not poison_class_up(5761) -> cast 5761
include _shared/stealth_rogue.dsl
# Tricks of the Trade 57934 on the tank on cooldown, within 30 yd: a cast the core refuses for sight or range ends the walk before every row below.
when knows(57934) and ready(57934) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and in_combat and not target_aura(57934) -> cast 57934 group_tank

# The Deathstalker priority of the stored Assassination guide, its open points after SimulationCraft's midnight Assassination list. Combo points
# are power(4), energy is power(3). Garrote is 703, Rupture 1943, Envenom 32645 (its buff has the same id), Crimson Tempest 1247227, Deathstalker's Mark
# 457129, Darkest Night 457280, Improved Garrote 392403 in stealth and 392401 for 6 s after it. A finisher goes out at five combo points, with
# Darkest Night at the most the rogue can hold.
# Garrote with Improved Garrote, which leaves it no cooldown, ahead of everything else: every Crimson Tempest after it copies the stronger bleed.
# In stealth and for 6 s after it, twice on the target: the second gives the combo points of the first Rupture.
when knows(703) and ready(703) and victim and in_combat and affordable(703) and (has_aura(392401) or has_aura(392403) or has_aura(1784) or has_aura(11327)) and target_aura_remaining(703) <= 20000 -> cast 703 victim
# In Stealth nothing else is pressed before that first Garrote: a Poisoned Knife, Fan of Knives or Crimson Tempest would end it. Shadowstep does not.
when has_aura(1784) and knows(36554) and ready(36554) and victim and encounter_in_progress and target_distance > 8 and target_distance <= 25 -> cast 36554 victim
when has_aura(1784) and knows(703) and victim and in_combat -> noop
# The cooldowns: Deathmark 360194, then Kingsbane 385627, then Vanish 1856 for an Improved Garrote. `burst_waits` keeps one for the stand ahead of the
# party, `boss_near` for the boss whose fight is about to begin, `off_pack` until the rogue stands at the pack.
# Deathmark on a target with both bleeds while Envenom runs, Kingsbane ready with it; in a pack once half of it or five enemies have the Rupture,
# two rounds of Crimson Tempest, and on a boss at once, whatever fights beside it. The two always run together,
# but a Kingsbane that went by itself does not call a Deathmark that is kept. `target_lives` keeps both off a member's prison and off a creature
# that dies before they have worked while another one beside it lives on.
when knows(360194) and ready(360194) and victim and in_combat and target_aura_remaining(703) > 0 and target_aura_remaining(1943) > 0 and self_aura_remaining(32645) > 2000 and target_lives(360194) and not burst_waits(360194) and not boss_near(360194) and (target_aura_remaining(385627) > 4000 or (not off_pack(8) and (not knows(385627) or cd_remaining(385627) <= 2000) and (encounter_in_progress or enemies_within(10) <= 1 or count(nearby_enemies, has_my_aura(1943)) >= 5 or count(nearby_enemies, has_my_aura(1943)) * 2 >= count(nearby_enemies, hp_pct > 0)))) -> cast 360194 victim
# Kingsbane right after Deathmark, or by itself when Deathmark is not back for the next one either. While a gather is drawn whose stand has
# Deathmark ready before Kingsbane would be back, both go there.
when knows(385627) and ready(385627) and victim and in_combat and affordable(385627) and target_aura_remaining(703) > 0 and target_aura_remaining(1943) > 0 and has_aura(32645) and target_lives(385627) and (target_aura_remaining(360194) > 0 or (not burst_waits(385627) and not boss_near(385627) and not off_pack(8) and (encounter_in_progress or enemies_within(10) <= 1 or count(nearby_enemies, has_my_aura(1943)) >= 5 or count(nearby_enemies, has_my_aura(1943)) * 2 >= count(nearby_enemies, hp_pct > 0)) and (not knows(360194) or cd_remaining(360194) > 52000 or (burst_waits(360194) and not (gather_in_ms >= 0 and gather_in_ms < 60000 and cd_remaining(360194) <= gather_in_ms)) or boss_near(360194)))) -> cast 385627 victim
# Vanish for Improved Garrote during Deathmark, while Deathmark is far away, or in a pack without any Garrote yet, which the rogue reached
# out of Stealth: Crimson Tempest copies that Garrote onto the whole pack. In a group, whose tank keeps the enemies.
when knows(1856) and ready(1856) and knows(381632) and victim and in_combat and is_in_instance and group_members >= 3 and not (has_aura(392401) or has_aura(392403) or has_aura(1784) or has_aura(11327)) and target_distance <= 5 and affordable(703) and not off_pack(8) and (target_aura_remaining(360194) > 0 or not knows(360194) or cd_remaining(360194) >= 60000 or (knows(1247227) and pull_gather != 1 and enemies_within(10) >= 3 and not any(nearby_enemies, has_my_aura(703)))) -> cast 1856 self
# Mark for Death 1293340 takes the marks left on another enemy over to the target, once that enemy is out of reach: in reach the finisher goes to it.
when knows(1293340) and ready(1293340) and victim and in_combat and affordable(1293340) and target_aura_remaining(457129) == 0 and target_hp_pct >= 20 and any(nearby_enemies, has_my_aura(457129)) and not any(nearby_enemies, distance <= 0 and has_my_aura(457129)) -> cast 1293340 victim

# Garrote on the target as it runs out. Neither it nor Rupture goes on a target without it while three others have it with time left: the next
# Crimson Tempest copies it there, and the finisher is an Envenom. `target_lives` keeps both off an enemy that dies
# before they have worked while another one beside it lives on, such as a totem beside its boss.
when knows(703) and ready(703) and victim and in_combat and affordable(703) and power(4) < max_power(4) and not dot_still_running(703) and not (knows(1247227) and target_aura_remaining(703) == 0 and count(nearby_enemies, has_my_aura(703, 8000)) >= 3) and target_lives(703) -> cast 703 victim
# In a pack Garrote and Rupture are renewed together, so that one round of Crimson Tempest copies both: each cast copies both bleeds onto two enemies,
# and bleeds that end apart take a round each.
when knows(703) and ready(703) and victim and in_combat and affordable(703) and power(4) < max_power(4) and knows(1247227) and enemies_within(10) >= 3 and target_aura_remaining(1943) >= 22000 and target_aura_remaining(703) <= 12000 and not (knows(1247227) and target_aura_remaining(703) == 0 and count(nearby_enemies, has_my_aura(703, 8000)) >= 3) and target_lives(703) -> cast 703 victim
when knows(1943) and ready(1943) and victim and in_combat and affordable(1943) and power(4) >= 5 and not has_aura(457280) and knows(1247227) and enemies_within(10) >= 3 and target_aura_remaining(703) >= 16000 and target_aura_remaining(1943) <= 14000 and not (knows(1247227) and target_aura_remaining(1943) == 0 and count(nearby_enemies, has_my_aura(1943, 8000)) >= 3) and target_lives(1943) -> cast 1943 victim
# Rupture on the target, not during Darkest Night, whose finisher takes no mark, unless no enemy has one: the opener.
when knows(1943) and ready(1943) and victim and in_combat and affordable(1943) and power(4) >= 5 and not dot_still_running(1943) and (not has_aura(457280) or not any(nearby_enemies, has_my_aura(1943))) and not (knows(1247227) and target_aura_remaining(1943) == 0 and count(nearby_enemies, has_my_aura(1943, 8000)) >= 3) and target_lives(1943) -> cast 1943 victim
# Envenom goes to the enemy that carries Deathstalker's Mark while it is in melee reach, whichever enemy the rogue fights: only there does it take a
# mark, and the last one brings Darkest Night. With Darkest Night it takes none.
when knows(32645) and ready(32645) and victim and in_combat and affordable(32645) and not has_aura(457280) and power(4) >= 5 and enemies_within(10) >= 2 and first(nearby_enemies, distance <= 0 and has_my_aura(457129)) -> cast 32645 first(nearby_enemies, distance <= 0 and has_my_aura(457129))
# Envenom: in a pack at once; on one target in the last 2 s of its buff, during Deathmark, or before the energy runs over.
when knows(32645) and ready(32645) and victim and in_combat and affordable(32645) and ((not has_aura(457280) and power(4) >= 5) or (has_aura(457280) and power(4) >= max_power(4))) and (enemies_within(10) >= 2 or self_aura_remaining(32645) <= 2000 or target_aura_remaining(360194) > 0 or power_pct(3) >= 70) -> cast 32645 victim

# Builders. Crimson Tempest while an enemy round the rogue lacks a bleed another one has with time left; its energy is waited for.
# A bleed with less than 8 s left is not copied: it is renewed first.
when knows(1247227) and ready(1247227) and victim and in_combat and affordable(1247227) and ((not has_aura(457280) and power(4) <= 4) or (has_aura(457280) and power(4) < max_power(4))) and enemies_within(10) >= 2 and ((any(nearby_enemies, has_my_aura(1943, 8000)) and any(nearby_enemies, not has_my_aura(1943, 1000))) or (any(nearby_enemies, has_my_aura(703, 8000)) and any(nearby_enemies, not has_my_aura(703, 1000)))) -> cast 1247227
when knows(1247227) and ready(1247227) and victim and in_combat and not affordable(1247227) and target_distance <= 8 and ((not has_aura(457280) and power(4) <= 4) or (has_aura(457280) and power(4) < max_power(4))) and enemies_within(10) >= 2 and ((any(nearby_enemies, has_my_aura(1943, 8000)) and any(nearby_enemies, not has_my_aura(1943, 1000))) or (any(nearby_enemies, has_my_aura(703, 8000)) and any(nearby_enemies, not has_my_aura(703, 1000)))) -> noop
# Fan of Knives 51723 from two enemies round the rogue, and on one for the last combo point of Darkest Night.
when knows(51723) and ready(51723) and victim and in_combat and affordable(51723) and ((not has_aura(457280) and power(4) <= 4) or (has_aura(457280) and power(4) < max_power(4))) and (enemies_within(10) >= 2 or (enemies_within(10) == 1 and has_aura(457280) and power(4) == max_power(4) - 1)) -> cast 51723
# One target: Shiv 5938 on cooldown, then Mutilate 1329.
when knows(5938) and ready(5938) and victim and in_combat and affordable(5938) and target_distance <= 5 and (enemies_within(10) <= 1 or not knows(51723)) and ((not has_aura(457280) and power(4) <= 4) or (has_aura(457280) and power(4) < max_power(4))) -> cast 5938 victim
when knows(1329) and ready(1329) and victim and in_combat and affordable(1329) and target_distance <= 5 and (enemies_within(10) <= 1 or not knows(51723)) and ((not has_aura(457280) and power(4) <= 4) or (has_aura(457280) and power(4) < max_power(4))) -> cast 1329 victim
# Shadowstep 36554 back to a boss, or to the next target of its fight, before any Poisoned Knife: it costs no global cooldown.
when knows(36554) and ready(36554) and victim and encounter_in_progress and target_distance > 8 and target_distance <= 25 -> cast 36554 victim
# Poisoned Knife 185565 only out of melee; on the way to a pack only with the energy full, which the area attacks there are worth more of.
when knows(185565) and ready(185565) and victim and in_combat and affordable(185565) and target_distance > 8 and power(4) < max_power(4) and (target_enemies_within(10) <= 1 or power(3) >= max_power(3) - 10) -> cast 185565 victim
