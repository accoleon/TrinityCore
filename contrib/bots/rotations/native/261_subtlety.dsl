strategy native
spec 261
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
# The trinket and the damage potion go out with Shadow Blades 121471, always; a rogue without them uses both on bosses.
when in_combat and is_in_instance and (has_aura(121471) or (not knows(121471) and boss_fight)) and carries(damage_potion) > 0 -> use_item damage_potion
when in_combat and (has_aura(121471) or (not knows(121471) and boss_fight)) -> use_trinket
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
# A hit already aimed at the rogue (a mark it carries): Feint as it is about to land, Cloak of Shadows and then Evasion (a physical hit) when Feint is
# not back. The reference rogues have Feint up at 31 of 34 Echoing Maul marks. The two rows below leave Feint alone while it would run
# out before the next hit at members picked at random and not be back for it.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and marked_hit_pct(1500) >= 40 -> cast 1966
when in_combat and knows(31224) and ready(31224) and not has_aura(1966) and marked_hit_pct(900) >= 60 -> cast 31224
when in_combat and knows(5277) and ready(5277) and not has_aura(1966) and not has_aura(31224) and marked_physical_pct(700) >= 60 -> cast 5277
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
include _shared/stealth_rogue.dsl
# Tricks of the Trade 1224098 stays on the party tank (an hour-long threat redirect; the reference recasts it on the
# Brewmaster nine times a run, before the pull and whenever it fell off) and Slice and Dice 315496 is cast before the pull
# (the reference: 99% uptime from three casts). A rogue whose spellbook holds only the older Tricks of the Trade 57934
# (a 30 s redirect) casts it on the tank on cooldown in combat.
# Both wait for the tank within 30 yd: a cast the core refuses for sight or range ends the walk before every row below.
when knows(1224098) and ready(1224098) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and not target_aura(1224098) -> cast 1224098 group_tank
when knows(57934) and not knows(1224098) and ready(57934) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and in_combat and not target_aura(57934) -> cast 57934 group_tank
when knows(315496) and ready(315496) and not in_combat and not movement_is_mounted and is_in_instance and not has_aura(315496) and affordable(315496) -> cast 315496
# The Trickster priority of the stored Subtlety guide, its open points after SimulationCraft's midnight Subtlety list. Combo points are
# power(4), energy is power(3); a finisher goes out at one below the combo point cap. Shadow Dance is 185313, Shadow Blades 121471, Secret
# Technique 280719, Shadow Techniques' stored combo points 196911, Ancient Arts' ready finisher 1269163, Coup de Grace ready 462128, a supercharged combo point left 470398.
# The opener: Shadowstrike 185438 from Stealth on any number of enemies. Shadow Dance cannot go out in Stealth, and a Shuriken Toss on the way would
# end it, so nothing else is pressed before; Shadowstep does not end it.
when has_aura(1784) and knows(185438) and ready(185438) and victim and in_combat and affordable(185438) -> cast 185438 victim
when has_aura(1784) and knows(36554) and ready(36554) and victim and encounter_in_progress and target_distance > 8 and target_distance <= 25 -> cast 36554 victim
when has_aura(1784) and knows(185438) and victim and in_combat -> noop
# The cooldowns go out one after the other: Goremaw's Bite, Shadow Dance, Shadow Blades, the trinket and the potion above, Secret Technique.
# `burst_waits` keeps one for the stand ahead of the party, `off_pack` until the rogue stands at the pack; once the first is out neither the
# rows nor the burst plan hold the others (BotBurstPlan::BurstBegun).
# Goremaw's Bite 426591 before Shadow Dance. Its 14 s repeat a share of the finishers' damage, so outside Shadow Blades it goes out just before the
# Secret Technique that comes next, with its Shadow Dance or alone while the next Dance is far: one global cooldown ahead of both, and only when the
# combo points on the bar and stored fill the bar and ready the finisher of Ancient Arts, so that no builder comes between. A Secret Technique
# planned within its length gets it. Shadow Blades get it too when it would not be back during them: its 45 s cooldown less their 16 s.
when knows(426591) and ready(426591) and victim and in_combat and affordable(426591) and (has_aura(121471) or (not burst_waits(426591) and not off_pack(8) and ((not burst_waits(121471) and (cd_remaining(121471) == 0 or cd_remaining(121471) >= 29000)) or (burst_waits(121471) and (burst_in_ms(121471) < 0 or burst_in_ms(121471) >= 29000))) and (not knows(280719) or (burst_waits(280719) and (burst_in_ms(280719) < 0 or burst_in_ms(280719) > 14000)) or (not burst_waits(280719) and cd_remaining(280719) <= 1500 and (not knows(185313) or has_aura(185313) or charges(185313) > 0 or cd_remaining(185313) < 1500 or cd_remaining(185313) >= 10000) and (not knows(1268939) or has_aura(1269163) or aura_stacks(196911) + power(4) >= max_power(4) + 5 or (aura_stacks(196911) < 5 and aura_stacks(196911) + power(4) >= max_power(4) - 1)))))) -> cast 426591 victim
# Shadow Dance 185313 at full combo points when Secret Technique is ready, or during Shadow Blades, the second one with 2 s left
# of Secret Technique's cooldown, which is then the second finisher in it, at the latest with 8 s of Shadow Blades left for it to fit in; not
# while Shadow Blades are less than 10 s from ready or from their planned press. Outside Shadow Blades it waits for the finisher Ancient Arts readies, which the builders
# below bring, unless too few points are stored for them to. It costs no global cooldown and never goes out during one (`ready` of Eviscerate 196819), which would take from its seconds.
when knows(185313) and ready(185313) and victim and in_combat and not has_aura(185313) and ready(196819) and power(4) >= max_power(4) - 1 and power(3) >= 30 and ((has_aura(121471) and (not knows(280719) or cd_remaining(280719) <= 2000 or self_aura_remaining(121471) <= 8000)) or (not has_aura(121471) and not burst_waits(185313) and not off_pack(8) and (not knows(280719) or (cd_remaining(280719) == 0 and not burst_waits(280719))) and ((cd_remaining(121471) == 0 and not burst_waits(121471)) or cd_remaining(121471) >= 10000 or (burst_waits(121471) and (burst_in_ms(121471) < 0 or burst_in_ms(121471) > 10000))) and (not knows(1268939) or has_aura(1269163) or aura_stacks(196911) < 5))) -> cast 185313
# Shadow Blades 121471 with the Shadow Dance that just went out.
when knows(121471) and ready(121471) and victim and in_combat and not burst_waits(121471) and not off_pack(8) and (has_aura(185313) or not knows(185313)) -> cast 121471
# At full combo points a builder readies the finisher Ancient Arts repeats when Secret Technique is ready or a combo point is supercharged:
# both belong to that finisher. A builder readies it only with five or more points stored (1268939). Shuriken Storm from three enemies round
# the rogue, else Shadowstrike in Shadow Dance.
when knows(1268939) and knows(197835) and ready(197835) and victim and in_combat and affordable(197835) and not has_aura(1269163) and aura_stacks(196911) >= 5 and (has_aura(470398) or (cd_remaining(280719) == 0 and (has_aura(185313) or charges(185313) > 0 or cd_remaining(185313) < 3000 or cd_remaining(185313) >= 10000))) and power(4) >= max_power(4) - 1 and enemies_within(10) >= 3 -> cast 197835 victim
when knows(1268939) and knows(185438) and ready(185438) and victim and in_combat and affordable(185438) and has_aura(185313) and not has_aura(1269163) and aura_stacks(196911) >= 5 and (has_aura(470398) or cd_remaining(280719) == 0) and power(4) >= max_power(4) - 1 -> cast 185438 victim
when knows(1268939) and knows(1752) and ready(1752) and victim and in_combat and affordable(1752) and target_distance <= 8 and not has_aura(185313) and not has_aura(1269163) and aura_stacks(196911) >= 5 and cd_remaining(280719) == 0 and (charges(185313) > 0 or cd_remaining(185313) < 3000 or cd_remaining(185313) >= 10000) and power(4) >= max_power(4) - 1 -> cast 1752 victim
# Finishers. Eviscerate or Coup de Grace first without Slice and Dice 315496: Cut to the Chase 51667 brings it. Slice and Dice itself without
# that talent.
when has_aura(51667) and knows(196819) and ready(196819) and victim and in_combat and affordable(196819) and not has_aura(315496) and power(4) >= max_power(4) - 1 -> cast 196819 victim
when knows(315496) and not has_aura(51667) and ready(315496) and victim and in_combat and affordable(315496) and not has_aura(315496) and power(4) >= 2 and target_hp_pct >= 25 -> cast 315496
# Secret Technique first in Shadow Dance, with Ancient Arts' ready finisher unless the Dance ends; it goes out alone only while the next
# Dance is 10 s and more away, half of what a charge takes to come back: spent alone just before it, both miss each other for the next one too. Alone it
# waits for Ancient Arts only while the points a builder needs for it are stored.
when knows(280719) and ready(280719) and victim and in_combat and affordable(280719) and power(4) >= max_power(4) - 1 and not off_pack(8) and (has_aura(185313) or has_aura(121471) or not burst_waits(280719)) and (has_aura(185313) or not knows(185313) or (charges(185313) == 0 and cd_remaining(185313) >= 10000)) and (not knows(1268939) or has_aura(1269163) or (has_aura(185313) and self_aura_remaining(185313) < 3000) or (not has_aura(185313) and aura_stacks(196911) < 5)) -> cast 280719 victim
# The other finishers leave the last 3 s before Secret Technique, 6 s while fewer than the five points Ancient Arts needs are stored, or the last
# 3 s before the Dance it waits for, to it, except in Shadow Dance, where it cannot go out yet, and
# while the party's plan keeps the Dance or the Shadow Blades it waits for. Coup de
# Grace replaces Eviscerate; Black Powder from three enemies round the rogue, with Potent Powder 1265952 from two.
when knows(196819) and ready(196819) and victim and in_combat and affordable(196819) and has_aura(462128) and power(4) >= max_power(4) - 1 and (has_aura(185313) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 6000 or (cd_remaining(280719) >= 3000 and (not knows(1268939) or aura_stacks(196911) >= 5)) or (charges(185313) == 0 and cd_remaining(185313) >= 3000 and cd_remaining(185313) < 10000) or off_pack(8) or (cd_remaining(121471) > 0 and cd_remaining(121471) < 10000 and not burst_waits(121471)) or (burst_waits(121471) and burst_in_ms(121471) >= 3000 and burst_in_ms(121471) <= 10000) or (burst_waits(185313) and not has_aura(121471))) -> cast 196819 victim
when knows(319175) and ready(319175) and in_combat and affordable(319175) and power(4) >= max_power(4) - 1 and (enemies_within(10) >= 3 or (knows(1265952) and enemies_within(10) >= 2)) and (has_aura(185313) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 6000 or (cd_remaining(280719) >= 3000 and (not knows(1268939) or aura_stacks(196911) >= 5)) or (charges(185313) == 0 and cd_remaining(185313) >= 3000 and cd_remaining(185313) < 10000) or off_pack(8) or (cd_remaining(121471) > 0 and cd_remaining(121471) < 10000 and not burst_waits(121471)) or (burst_waits(121471) and burst_in_ms(121471) >= 3000 and burst_in_ms(121471) <= 10000) or (burst_waits(185313) and not has_aura(121471))) -> cast 319175
when knows(196819) and ready(196819) and victim and in_combat and affordable(196819) and power(4) >= max_power(4) - 1 and (has_aura(185313) or not knows(280719) or burst_waits(280719) or cd_remaining(280719) >= 6000 or (cd_remaining(280719) >= 3000 and (not knows(1268939) or aura_stacks(196911) >= 5)) or (charges(185313) == 0 and cd_remaining(185313) >= 3000 and cd_remaining(185313) < 10000) or off_pack(8) or (cd_remaining(121471) > 0 and cd_remaining(121471) < 10000 and not burst_waits(121471)) or (burst_waits(121471) and burst_in_ms(121471) >= 3000 and burst_in_ms(121471) <= 10000) or (burst_waits(185313) and not has_aura(121471))) -> cast 196819 victim
# Vanish 1856 on cooldown with few combo points, for one more Shadowstrike; in a group, whose tank keeps the enemies.
when knows(1856) and ready(1856) and knows(185438) and victim and in_combat and is_in_instance and group_members >= 3 and not has_aura(185313) and not has_aura(1784) and not has_aura(11327) and power(4) <= 2 and power(3) >= 50 and target_distance <= 5 -> cast 1856 self
# Builders, outside Shadow Dance above 60 energy: Shuriken Storm 197835 from two enemies round the rogue, else Shadowstrike 185438 in Shadow
# Dance and stealth, else Sinister Strike 1752 (Backstab 53).
when knows(197835) and ready(197835) and victim and in_combat and affordable(197835) and enemies_within(10) >= 2 and (power(3) > 60 or has_aura(185313)) and not has_aura(1784) and not has_aura(11327) -> cast 197835 victim
when knows(185438) and ready(185438) and victim and in_combat and affordable(185438) and (has_aura(185313) or has_aura(1784) or has_aura(11327)) -> cast 185438 victim
when knows(1752) and ready(1752) and victim and in_combat and affordable(1752) and target_distance <= 8 and not has_aura(185313) and (power(3) > 60 or not knows(185313)) -> cast 1752 victim
# Shadowstep 36554 back to a boss, or to the next target of its fight, before any Shuriken Toss: it costs no global cooldown, and the logged
# rogues strike 0.2 s after it.
when knows(36554) and ready(36554) and victim and encounter_in_progress and target_distance > 8 and target_distance <= 25 -> cast 36554 victim
# Shuriken Toss 114014 only out of melee; on the way to a pack only with the energy full, which the area attacks there are worth more of.
when knows(114014) and ready(114014) and victim and in_combat and target_distance > 8 and (target_enemies_within(10) <= 1 or power(3) >= max_power(3) - 10) -> cast 114014 victim
