strategy native
spec 261
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
# The shared trinket and potion rows, both kept for Shadow Blades 121471 unless those are more than 25 s away.
when in_combat and (not knows(121471) or has_aura(121471) or cd_remaining(121471) > 25000) and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) and (role != healer or not keystone_running or encounter_in_progress or party_lost_pct >= 120) -> use_item damage_potion
when in_combat and (not knows(121471) or has_aura(121471) or cd_remaining(121471) > 25000) and ((role != healer and not burst_waits_for_stand and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or (victim and target_enemies_within(10) >= 4))))) or (role == healer and ((boss_fight and (not keystone_running or (raid_damage_ms >= 2500 and raid_damage_ms <= 8000))) or (is_in_instance and group_members <= 5 and not (keystone_running and encounter_in_progress) and (count(party_members, alive and role != tank and projected_loss_pct(5000) >= 35) >= 2 or (stand_ms > 0 and pack_stacked(8, 70)) or (stand_ms == 0 and not keystone_running and pull_gather == 0 and count(party_members, alive and hp_pct <= 80) >= 2 and count(party_members, alive and projected_hp_pct < 70) >= 1)))))) -> use_trinket
include _shared/leaving_rogue.dsl
# Cloak of Shadows ends a magic root.
include _kits/break_root.dsl 31224

# step 0: 1766 Kick
include _kits/kick.dsl 1766 6
# step 1: 5277 Evasion
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# Cloak of Shadows 31224 on the bot's own deadly projection ahead of Evasion (a magic leech such as Feast of Misery is not
# dodged); Rq8vjW6TXLaMwYPA#1 Outlaw casts Cloak 6, Evasion 6, Feint 57 and Crimson Vial 9 times.
# Feint 1966 on the bot's own deadly projection first (it comes back in 15 s, so the defensive lane spends it before Cloak and
# Evasion): The Hoardmonger's Ravenous Bellow is an area hit, and the +24 reference Outlaw Feints at each of its six bellows.
# It lasts 6 s: a deadly projection 5.5 to 12 s ahead of a declared hit at random members leaves it for that hit's mark.
when knows(1966) and self_level >= 10 and ready(1966) and in_combat and self_deadly and not has_aura(1966) and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966 self
include _kits/defend_deadly.dsl 31224 58
include _kits/defend_deadly.dsl 5277 21
include _kits/defend_hp.dsl 5277 21 35
# Cloak of Shadows takes a magic debuff that would cost 60 percent or more of the rogue's health off it at once (Glacial Torment
# 1235549 of the Sentinel of Winter): one application fewer for the healer's cure, which the dispel plan spends on another bearer
# meanwhile (`BotDispelPlan::Config::SelfCureLossPct`). Held like the rows above for a raid damage window that needs it.
when in_combat and knows(31224) and ready(31224) and aura_loss_pct(1) >= 60 and not defensive_held -> cast 31224
# Crimson Vial 185311 on a hurt rogue (a heal over 4 s, 30 s cooldown, off the raid damage plan): the reference Outlaw casts it
# 0.9 to 6.5 s after The Hoardmonger's third to sixth bellow. Also against periodic damage nobody will dispel that would leave a
# quarter of the health or less, in combat or after it (Evasion and Cloak of Shadows stop no bleed).
when (knows(185311) and ready(185311) and not has_aura(185311) and ((in_combat and self_hp_pct <= 60) or (group_members < 10 and aura_loss_pct(0) > 0 and aura_lowest_pct <= 25)) and affordable(185311)) and not burner_first(10) -> cast 185311 self
# A hit already aimed at the rogue (a mark it carries): Feint as it is about to land, Cloak of Shadows and then Evasion when Feint is
# not back. The reference rogues have Feint up at 31 of 34 Echoing Maul marks. The two rows below leave Feint alone while it would run
# out before the next hit at members picked at random and not be back for it.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and marked_hit_pct(1500) >= 40 -> cast 1966
when in_combat and knows(31224) and ready(31224) and not has_aura(1966) and marked_hit_pct(900) >= 60 -> cast 31224
when in_combat and knows(5277) and ready(5277) and not has_aura(1966) and not has_aura(31224) and marked_hit_pct(700) >= 60 -> cast 5277
# Feint 1966 while the tank draws a chained gather and creatures attack the rogue (the tagger brings its tags to the stand:
# the +24 reference Outlaw, Rq8vjW6TXLaMwYPA#1, Feints 3.4 s before its first stand), or on a hurt rogue.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and ((pull_gather == 1 and attackers >= 2) or self_hp_pct <= 50) and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966
# Feint on a party-wide hit on its way that lands on the rogue (it is projected to lose 20 percent of its health within 3 s
# while two or more members other than the tank are projected to lose 20 percent within 4 s: an area cast with its ticks,
# a channel's or an aura's ticks, Feast of Misery), in a party (under 10 members): the reference Outlaw (Rq8vjW6TXLaMwYPA#1,
# +24) Feints 57 times in the run, at a Feast of Misery's first tick. It goes out as the first hit is about to land
# (1.2 s), so its 6 s cover the hits that follow (Spoiled Supplies' three waves land 1.1 to 5.5 s after the cast).
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and group_members < 10 and projected_loss_pct(1200) >= 10 and projected_loss_pct(3000) >= 20 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and (random_hit_ms < 5500 or random_hit_ms > 12000) and not defensive_held -> cast 1966
# Shiv 5938 on an enraged enemy in melee reach: it removes the enrage.
include _kits/soothe_enrage.dsl 5938
# Lethal poison: Instant Poison 315584, Wound Poison only when it is not known; one lethal poison is up at a time (poison_class_up). The
# poisons are applied out of combat only (they last an hour).
when knows(315584) and self_level >= 10 and ready(315584) and not in_combat and not own_aura_up(315584) and not weapon_imbued(315584) and not poison_class_up(315584) -> cast 315584
when knows(8679) and self_level >= 23 and ready(8679) and not in_combat and not own_aura_up(8679) and not weapon_imbued(8679) and not poison_class_up(8679) -> cast 8679
# step 4: 381637 Atrophic Poison
when knows(381637) and self_level >= 10 and ready(381637) and not in_combat and not own_aura_up(381637) and not weapon_imbued(381637) and not poison_class_up(381637) -> cast 381637
# step 5: 5761 Numbing Poison
when knows(5761) and self_level >= 54 and ready(5761) and not in_combat and not own_aura_up(5761) and not weapon_imbued(5761) and not poison_class_up(5761) -> cast 5761
# step 6: 3408 Crippling Poison
when knows(3408) and self_level >= 10 and ready(3408) and not in_combat and not own_aura_up(3408) and not weapon_imbued(3408) and not poison_class_up(3408) -> cast 3408
# Tricks of the Trade 1224098 stays on the party tank (an hour-long threat redirect; the reference recasts it on the
# Brewmaster nine times a run, before the pull and whenever it fell off) and Slice and Dice 315496 is cast before the pull
# (the reference: 99% uptime from three casts). A rogue whose spellbook holds only the older Tricks of the Trade 57934
# (a 30 s redirect) casts it on the tank on cooldown in combat.
# Both wait for the tank within 30 yd: a cast the core refuses for sight or range ends the walk before every row below.
when knows(1224098) and ready(1224098) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and not target_aura(1224098) -> cast 1224098 group_tank
when knows(57934) and not knows(1224098) and ready(57934) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and in_combat and not target_aura(57934) -> cast 57934 group_tank
when knows(315496) and ready(315496) and not in_combat and not movement_is_mounted and is_in_instance and not has_aura(315496) and affordable(315496) -> cast 315496
# The priority after SimulationCraft's midnight Subtlety list. Combo points are power(4), energy is power(3); a finisher goes out at one
# below the combo point cap. Shadow Dance is 185313, Shadow Blades 121471, Secret Technique 280719, Shadow Techniques' stored combo
# points 196911, Ancient Arts' ready finisher 1269163, Coup de Grace ready 462128, the class set 1296592.
# Goremaw's Bite 426591 as the last attack before the Shadow Blades and Shadow Dance of the rows below, which gives the whole Dance to
# finishers and their repeat 1309274; the energy left pays for Secret Technique. Shadow Blades and Shadow Dance wait for a Goremaw's Bite
# that is ready or within 6 s of it, so that its 14 s cover Secret Technique; the logged rogues cast it 1 s before the Technique.
# Its 45 s cooldown is half of Shadow Blades': within 40 s of the Blades, or while they are held for a stand, it is kept for them and
# Shadow Dance goes without it, so that every Shadow Blades has one.
when knows(426591) and ready(426591) and victim and in_combat and affordable(426591) and not burst_waits(426591) and knows(185313) and not has_aura(185313) and charges(185313) >= 1 and power(4) >= max_power(4) - 1 and (target_enemies_within(10) * 2 >= enemies_within(20) or power(3) >= max_power(3) - 10) and not off_pack(8) and power(3) >= 55 and (not knows(1268939) or has_aura(1269163)) and (has_aura(121471) or not knows(280719) or cd_remaining(280719) == 0) and (not knows(121471) or cd_remaining(121471) > 40000 or burst_waits(121471) or (cd_remaining(121471) == 0 and not burst_waits(121471) and pack_stacked(8, 60))) -> cast 426591 victim
# Goremaw's Bite 426591 in Shadow Dance, while Ancient Arts has no finisher ready and Secret Technique comes within its 14 s. It is kept for
# Shadow Blades that are less than its 45 s cooldown away: the logged rogue casts one just before 17 of 18 Shadow Blades.
# In the last seconds before that it goes out whatever else is ready: the logged rogues cast one 45 to 48 s after each Shadow Blades.
# One that comes back after Shadow Blades went out follows at once: their hits and its repeat add to the same finishers.
# While Shadow Blades wait for a stand or a boss farther away than that cooldown (`burst_waits` of the Blades alone) it goes out as well.
when knows(426591) and ready(426591) and victim and in_combat and affordable(426591) and (not burst_waits(426591) or has_aura(121471)) and (((has_aura(185313) or not knows(185313)) and not has_aura(1269163) and (not knows(280719) or cd_remaining(280719) < 10000)) or (knows(121471) and cd_remaining(121471) <= 47000) or self_aura_remaining(121471) > 4000) and (not knows(121471) or cd_remaining(121471) > 40000 or burst_waits(121471)) -> cast 426591 victim
# Shadow Blades with a Shadow Dance to follow, once the pack stacks (`pack_stacked(8, 60)`), and held for a far larger stand seconds
# away (`burst_waits`): the reference casts 18 in 30 minutes, each with its Voracious Heart of Ula'tek, a Shadow Dance and
# Secret Technique.
# Right after the Goremaw's Bite they do not wait for Ancient Arts' ready finisher: each builder in between is a second of its 14 s.
when knows(121471) and ready(121471) and victim and in_combat and not burst_waits(121471) and pack_stacked(8, 60) and not has_aura(185313) and power(4) >= max_power(4) - 1 and power(3) >= 30 and (not knows(185313) or charges(185313) >= 1) and (has_aura(1269163) or not knows(1268939) or (knows(426591) and cd_remaining(426591) > 36000)) and (not knows(426591) or cd_remaining(426591) > 6000) and (not knows(280719) or cd_remaining(280719) < 4000) -> cast 121471
# Goremaw's Bite, Shadow Dance and Secret Technique stay ready while the gather closes on its stand (`burst_waits` of their own cooldowns):
# spent seconds before it, they leave Shadow Blades without them for the stand's first 15 s.
# Shadow Dance for a ready Secret Technique at full combo points; a second one inside Shadow Blades as soon as the
# first has ended, whether Secret Technique is back or not: the logged rogues never leave it out, 9 s after Shadow Blades in the median. It waits for Shadow Blades that
# are about to be ready, unless those wait for a stand themselves, for Goremaw's Bite as above, and for the builder below that readies the
# finisher Ancient Arts repeats.
# Shadow Blades last 16 s, the first Dance 8 s of them: the second one follows at once, and only in their last 4 s waits for Secret Technique.
when knows(185313) and ready(185313) and victim and in_combat and not has_aura(185313) and (has_aura(121471) or not knows(280719) or not burst_waits(280719)) and power(4) >= max_power(4) - 1 and (target_enemies_within(10) * 2 >= enemies_within(20) or power(3) >= max_power(3) - 10) and not off_pack(8) and power(3) >= 30 and ((self_aura_remaining(121471) > 4000 and cd_remaining(280719) > 0) or not knows(280719) or (cd_remaining(280719) == 0 and (cd_remaining(121471) >= 7000 or not knows(121471) or burst_waits(121471)) and (not knows(426591) or cd_remaining(426591) > 6000 or burst_waits(121471) or (cd_remaining(121471) > 0 and cd_remaining(121471) <= 40000)) and (not knows(1268939) or has_aura(1269163)))) -> cast 185313
# Secret Technique strikes round the target: it, its Goremaw's Bite and its Shadow Dance wait while the target stands off the pack (at
# most until the energy is full), and as long as the rogue is off the pack (`off_pack`).
# Secret Technique goes out only with the finisher Ancient Arts readies: its Ancient Arts clone hits harder than the rogue's own strike, and the logged rogues never
# cast it without. At full combo points with three or more stored, builders ready it before Secret Technique; with fewer a finisher makes room. On four
# enemies and more a full store (13 of 14) does the same for every finisher, in Shadow Blades too: below that a refilled bar goes straight
# into the next Black Powder, and the Shuriken Storm that refills the empty bar after it readies the finisher as well.
when knows(1268939) and knows(197835) and ready(197835) and victim and in_combat and affordable(197835) and not has_aura(1269163) and aura_stacks(196911) >= 3 and (cd_remaining(280719) == 0 or (target_enemies_within(10) >= 4 and aura_stacks(196911) >= 13)) and power(4) >= max_power(4) - 1 and target_enemies_within(10) >= 3 and enemies_within(10) * 2 >= target_enemies_within(10) -> cast 197835 victim
when knows(1268939) and knows(185438) and ready(185438) and victim and in_combat and affordable(185438) and has_aura(185313) and not has_aura(1269163) and aura_stacks(196911) >= 3 and cd_remaining(280719) == 0 and power(4) >= max_power(4) - 1 and target_enemies_within(10) <= 2 -> cast 185438 victim
when knows(1268939) and knows(1752) and ready(1752) and victim and in_combat and affordable(1752) and target_distance <= 8 and not has_aura(185313) and not has_aura(1269163) and aura_stacks(196911) >= 3 and cd_remaining(280719) == 0 and power(4) >= max_power(4) - 1 and target_enemies_within(10) <= 2 -> cast 1752 victim
# Finishers. Slice and Dice 315496 lapses only before the first Eviscerate or Coup de Grace, whose Cut to the Chase extends it.
when knows(315496) and ready(315496) and victim and in_combat and affordable(315496) and not has_aura(315496) and power(4) >= 2 and target_hp_pct >= 25 -> cast 315496
when knows(280719) and ready(280719) and victim and in_combat and affordable(280719) and (has_aura(185313) or has_aura(121471) or not burst_waits(280719)) and (not knows(1268939) or has_aura(1269163)) and power(4) >= max_power(4) - 1 and (target_enemies_within(10) * 2 >= enemies_within(20) or power(3) >= max_power(3) - 10) and not off_pack(8) and (has_aura(185313) or not knows(185313) or charges(185313) == 0) -> cast 280719 victim
# On the last 12 s of the way to a stand or a boss whose burst names Secret Technique (`burst_in_ms`, `stand_in_ms`) no finisher goes out: the rogue
# arrives with a full bar, stored Shadow Techniques and the finisher Ancient Arts readies. A full store at full energy lets one go.
# Coup de Grace replaces Eviscerate; outside Shadow Dance the finishers leave the last 3 s before Secret Technique to it, or
# before the Goremaw's Bite it waits for; off the pack and while the burst plan holds Secret Technique they go out.
# Black Powder and Coup de Grace with Ancient Arts' ready finisher fill the combo points again at once, so they wait for the last second only.
when knows(196819) and ready(196819) and victim and in_combat and affordable(196819) and has_aura(462128) and power(4) >= max_power(4) - 1 and (has_aura(185313) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 3000 or (cd_remaining(280719) == 0 and knows(1268939) and not has_aura(1269163) and aura_stacks(196911) < 3) or (has_aura(1269163) and cd_remaining(280719) >= 1000) or (knows(426591) and cd_remaining(426591) >= 3000 and cd_remaining(426591) <= 6000) or off_pack(8)) and (has_aura(185313) or has_aura(121471) or not knows(1268939) or cd_remaining(280719) > 6000 or (aura_stacks(196911) >= 13 and power(3) >= max_power(3) - 10) or not ((burst_in_ms(280719) >= 0 and burst_in_ms(280719) <= 12000) or (stand_in_ms >= 0 and stand_in_ms <= 12000))) -> cast 196819 victim
# Black Powder from four enemies: on two and three it deals little more than the Eviscerate that kills one of them. It strikes round the rogue: on the way to the pack the
# combo points wait until half of the creatures round the target stand round the rogue, at most until the energy is full.
when knows(319175) and ready(319175) and in_combat and affordable(319175) and power(4) >= max_power(4) - 1 and target_enemies_within(10) >= 4 and (enemies_within(10) * 2 >= target_enemies_within(10) or power(3) >= max_power(3) - 10) and (has_aura(185313) or has_aura(121471) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 3000 or (cd_remaining(280719) == 0 and knows(1268939) and not has_aura(1269163) and aura_stacks(196911) < 3) or (has_aura(1269163) and cd_remaining(280719) >= 1000) or (knows(426591) and cd_remaining(426591) >= 3000 and cd_remaining(426591) <= 6000) or off_pack(8)) and (has_aura(185313) or has_aura(121471) or not knows(1268939) or cd_remaining(280719) > 6000 or (aura_stacks(196911) >= 13 and power(3) >= max_power(3) - 10) or not ((burst_in_ms(280719) >= 0 and burst_in_ms(280719) <= 12000) or (stand_in_ms >= 0 and stand_in_ms <= 12000))) -> cast 319175
when knows(196819) and ready(196819) and victim and in_combat and affordable(196819) and power(4) >= max_power(4) - 1 and (not knows(319175) or enemies_within(10) * 2 >= target_enemies_within(10) or power(3) >= max_power(3) - 10) and (has_aura(185313) or has_aura(121471) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 3000 or (cd_remaining(280719) == 0 and knows(1268939) and not has_aura(1269163) and aura_stacks(196911) < 3) or (knows(426591) and cd_remaining(426591) >= 3000 and cd_remaining(426591) <= 6000) or off_pack(8)) and (has_aura(185313) or has_aura(121471) or not knows(1268939) or cd_remaining(280719) > 6000 or (aura_stacks(196911) >= 13 and power(3) >= max_power(3) - 10) or not ((burst_in_ms(280719) >= 0 and burst_in_ms(280719) <= 12000) or (stand_in_ms >= 0 and stand_in_ms <= 12000))) -> cast 196819 victim
# Vanish 1856 for one more Shadowstrike on a boss that stands alone, between two Shadow Dances with room for its combo points: the +24
# reference (nMqTCFLx9XH31vG6#14) casts 5 in 30 minutes, each with a Shadowstrike 0.1 to 0.6 s later. Its threat drop costs nothing beside
# a tank; while the rogue leaves or retreats `_shared/leaving_rogue.dsl` casts it.
when knows(1856) and ready(1856) and knows(185438) and victim and boss_fight and is_in_instance and group_members >= 3 and not has_aura(185313) and not has_aura(1784) and not has_aura(11327) and (not knows(185313) or charges(185313) == 0) and power(3) >= 45 and max_power(4) - power(4) >= 3 and target_distance <= 5 and target_enemies_within(10) <= 1 and attackers == 0 -> cast 1856 self
# Builders, outside Shadow Dance above 60 energy: Shadowstrike 185438 in Shadow Dance on up to three enemies, Shuriken Storm on four (outside on three),
# Sinister Strike 1752 (Backstab 53) on one and two. Shuriken Storm strikes round the rogue: on the way to the pack it waits for half of the
# creatures round the target, so that the rogue arrives with its energy.
when knows(185438) and ready(185438) and victim and in_combat and affordable(185438) and (has_aura(185313) or has_aura(1784) or has_aura(11327)) and (target_enemies_within(10) <= 3 or not knows(197835)) -> cast 185438 victim
when knows(197835) and ready(197835) and victim and in_combat and affordable(197835) and target_enemies_within(10) >= 3 and enemies_within(10) * 2 >= target_enemies_within(10) and (power(3) > 60 or has_aura(185313)) -> cast 197835 victim
when knows(1752) and ready(1752) and victim and in_combat and affordable(1752) and target_distance <= 8 and not has_aura(185313) and (power(3) > 60 or not knows(185313)) -> cast 1752 victim
# Shadowstep 36554 back to a boss, or to the next target of its fight, before any Shuriken Toss: it costs no global cooldown, and the logged
# rogues strike 0.2 s after it.
when knows(36554) and ready(36554) and victim and encounter_in_progress and target_distance > 8 and target_distance <= 25 -> cast 36554 victim
# Shuriken Toss 114014 only out of melee; on the way to a pack only with the energy full, which the area attacks there are worth more of.
when knows(114014) and ready(114014) and victim and in_combat and target_distance > 8 and (target_enemies_within(10) <= 1 or power(3) >= max_power(3) - 10) -> cast 114014 victim
