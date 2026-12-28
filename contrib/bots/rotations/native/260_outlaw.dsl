strategy native
spec 260
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/leaving_rogue.dsl
# Cloak of Shadows ends a magic root.
include _kits/break_root.dsl 31224

# step 0: 1766 Kick
include _kits/kick.dsl 1766 6
# Shiv 5938 on an enraged enemy in melee reach: it removes the enrage (the +24 reference Outlaw, Rq8vjW6TXLaMwYPA#1, casts it
# on the Territorial Matriarchs' Mother's Wrath 1238053).
include _kits/soothe_enrage.dsl 5938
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
# 0.9 to 6.5 s after The Hoardmonger's third to sixth bellow.
when in_combat and knows(185311) and ready(185311) and not has_aura(185311) and self_hp_pct <= 60 and affordable(185311) and not burner_first(10) -> cast 185311 self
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
# Lethal poison: Instant Poison 315584 (the reference Outlaw's: 315585 strikes 103/min on The Hoardmonger, Rq8vjW6TXLaMwYPA#1);
# Wound Poison only when Instant Poison is not known. One lethal poison is up at a time (poison_class_up).
# The poisons are applied out of combat only (they last an hour): the reference Outlaw casts none in a pull.
when knows(315584) and self_level >= 10 and ready(315584) and not in_combat and not own_aura_up(315584) and not weapon_imbued(315584) and not poison_class_up(315584) -> cast 315584
when knows(8679) and self_level >= 23 and ready(8679) and not in_combat and not own_aura_up(8679) and not weapon_imbued(8679) and not poison_class_up(8679) -> cast 8679
# step 4: 381637 Atrophic Poison
when knows(381637) and self_level >= 10 and ready(381637) and not in_combat and not own_aura_up(381637) and not weapon_imbued(381637) and not poison_class_up(381637) -> cast 381637
# step 5: 5761 Numbing Poison
when knows(5761) and self_level >= 54 and ready(5761) and not in_combat and not own_aura_up(5761) and not weapon_imbued(5761) and not poison_class_up(5761) -> cast 5761
# step 6: 3408 Crippling Poison
when knows(3408) and self_level >= 10 and ready(3408) and not in_combat and not own_aura_up(3408) and not weapon_imbued(3408) and not poison_class_up(3408) -> cast 3408
include _shared/stealth_rogue.dsl
# Single-target priority after SimulationCraft's midnight Outlaw list. Combo points are power(4); energy is power(3).
# Roll the Bones 1214909 lands on one set aura: One of a Kind 1214933, Double Trouble 1214934, Triple Threat 1214935, Jackpot 1214937.
# Cooldowns: Adrenaline Rush, Blade Flurry at 2+ targets, Roll the Bones when no set is up, on One of a Kind, or on
# Double Trouble with Loaded Dice 256171 (SimulationCraft `roll_the_bones`), Keep It Rolling only on Triple Threat or Jackpot, the sets it keeps (the +24
# reference Outlaw, Rq8vjW6TXLaMwYPA#1, rolls Jackpot with Loaded Dice and keeps it 0-125 s with Keep It Rolling at 1.3
# and 54.9 s after the roll: Jackpot on 95% of its hits), Blade Rush on cooldown, inside Adrenaline Rush too (the
# reference's Blade Rush every 7-12 s through its Adrenaline Rushes), Preparation.
# Tricks of the Trade 1224098 stays on the party tank (an hour-long threat redirect; the reference recasts it on the
# Brewmaster nine times a run, before the pull and whenever it fell off) and Slice and Dice 315496 is cast before the pull
# (the reference: 99% uptime from three casts). A rogue whose spellbook holds only the older Tricks of the Trade 57934
# (a 30 s redirect) casts it on the tank on cooldown in combat.
# Both wait for the tank within 30 yd: a cast the core refuses for sight or range ends the walk before every row below.
when knows(1224098) and ready(1224098) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and not target_aura(1224098) -> cast 1224098 group_tank
when knows(57934) and not knows(1224098) and ready(57934) and group_tank and count(party_members, role == tank and distance <= 30) >= 1 and in_combat and not target_aura(57934) -> cast 57934 group_tank
when knows(315496) and ready(315496) and not in_combat and not movement_is_mounted and is_in_instance and not has_aura(315496) and affordable(315496) -> cast 315496
# At a chained gather's stand (`pull_gather` 2) Blade Flurry and Roll the Bones are up before the pack reaches the Rogue: the
# reference Outlaw casts them 2.7 and 1.7 s before its stands.
when knows(13877) and ready(13877) and not victim and pull_gather == 2 and affordable(13877) and not has_aura(13877) -> cast 13877
# A ready Adrenaline Rush goes out ahead of the roll (Wowhead's opener): its Loaded Dice 256171 raise the roll by one set.
when knows(1214909) and ready(1214909) and not victim and pull_gather == 2 and affordable(1214909) and (has_aura(256171) or not ready(13750)) and not has_aura(1214933) and not has_aura(1214934) and not has_aura(1214935) and not has_aura(1214937) -> cast 1214909
# Adrenaline Rush 13750 waits until the chained gather's pack stacks (`pack_stacked(8, 60)`: 60 percent of the creatures
# fighting the party within 8 yd of the tank or of the target), and in a small fight with a far larger stand seconds away
# (`burst_waits_for_stand`) for that stand: the reference Outlaw casts it 1.9 to 3 s into its stands.
# With Improved Adrenaline Rush 395422 it fills the combo points as it starts, so it waits for a finisher to have spent them (2 or fewer).
when knows(13750) and ready(13750) and in_combat and victim and not burst_waits_for_stand and pack_stacked(8, 60) and not has_aura(13750) and (not knows(395422) or power(4) <= 2) -> cast 13750
# The damage potion on the rule of `_shared/trinkets.dsl`, inside Adrenaline Rush or the party's Bloodlust; the on-use trinkets on its damage
# dealer's rule inside Adrenaline Rush, one that comes ready with more than 30 s left on that cooldown at once.
when in_combat and victim and target_distance <= 10 and carries(damage_potion) > 0 and not potion_waits_for_lust and (pull_gather == 0 or stand_ms > 0) and (boss_fight or stand_ms > 0 or (keystone_running and (has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)))) and (has_aura(13750) or not knows(13750) or has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)) -> use_item damage_potion
when in_combat and victim and target_distance <= 10 and not burst_waits_for_stand and (pull_gather == 0 or stand_ms > 0) and (boss_fight or (is_in_instance and group_members <= 5 and (enemies_within(10) >= 4 or target_enemies_within(10) >= 4))) and (has_aura(13750) or not knows(13750) or cd_remaining(13750) > 30000) -> use_trinket
# Blade Flurry on cooldown at three enemies or more, ahead of the finishers (Wowhead's area list), at two when it is not up.
when knows(13877) and ready(13877) and in_combat and affordable(13877) and (target_enemies_within(8) >= 3 or (target_enemies_within(8) == 2 and not has_aura(13877))) -> cast 13877
when knows(1214909) and ready(1214909) and in_combat and victim and affordable(1214909) and (has_aura(256171) or not ready(13750) or pull_gather != 2) and not has_aura(1214933) and not has_aura(1214934) and not has_aura(1214935) and not has_aura(1214937) -> cast 1214909
when knows(1214909) and ready(1214909) and in_combat and victim and affordable(1214909) and (has_aura(1214933) or (has_aura(1214934) and has_aura(256171))) -> cast 1214909
when knows(381989) and ready(381989) and in_combat and (has_aura(1214935) or has_aura(1214937)) -> cast 381989
# Blade Rush on cooldown at any number of enemies, inside Adrenaline Rush too: the reference Outlaw gives it 5 percent of its casts on one
# enemy and 3 to 9 percent on more.
when knows(271877) and ready(271877) and in_combat and victim -> cast 271877 victim
# Preparation 1277933 on cooldown, but not in a fight's last seconds (`burst_waits_for_stand`): the Adrenaline Rush it gives back would
# start with nothing left to strike.
when knows(1277933) and ready(1277933) and in_combat and not burst_waits_for_stand and cd_remaining(13750) > 30000 and cd_remaining(315341) > 0 and cd_remaining(51690) > 0 -> cast 1277933
# Killing Spree 51690 belongs to Adrenaline Rush: its charged combo points (Supercharger 470347) strengthen it, and the +24
# reference Outlaw casts all six of its Killing Sprees 0.3-4.4 s after an Adrenaline Rush. Restless Blades shortens both
# 3 min cooldowns alike, so one cast outside Adrenaline Rush is only taken with Adrenaline Rush over 2 min away.
when knows(51690) and ready(51690) and in_combat and victim and affordable(51690) and power(4) >= max_power(4) - 1 and (has_aura(13750) or cd_remaining(13750) > 120000) -> cast 51690 victim
# The Outlaw 12.1 class set 4-piece's 1301405 makes the next Dispatch free at the maximum combo points and spends none: cast it
# at any combo points while Between the Eyes recovers (SimulationCraft `finish_condition`, `buff.fang_strike.up`).
when knows(2098) and ready(2098) and in_combat and victim and has_aura(1301405) and cd_remaining(315341) > 0 -> cast 2098
# Finishers at one below the combo point cap: Between the Eyes, Dispatch (Coup de Grace replaces it; Eviscerate without Dispatch).
when knows(315341) and ready(315341) and in_combat and affordable(315341) and power(4) >= max_power(4) - 1 -> cast 315341
when knows(2098) and ready(2098) and in_combat and affordable(2098) and power(4) >= max_power(4) - 1 -> cast 2098
when knows(196819) and ready(196819) and in_combat and affordable(196819) and not knows(2098) and power(4) >= max_power(4) - 1 -> cast 196819
# Deft Maneuvers 381878 makes Blade Flurry's initial strike a builder (a combo point per enemy struck): at two enemies it goes ahead of the
# other builders at two combo points under the cap or fewer, never on one, where Sinister Strike and its Unseen Blade deal more.
when knows(13877) and knows(381878) and ready(13877) and in_combat and affordable(13877) and target_enemies_within(8) == 2 and power(4) <= max_power(4) - 2 -> cast 13877
# Builders: with Fan the Hammer 381846 a Pistol Shot fires up to three shots, a combo point each with Quick Draw 196938 and one of
# its own: it is cast at four or more combo points under the cap, or before Opportunity 195627 is lost to its cap of six
# charges or its last 2 s (SimulationCraft `actions.build`). Ambush only while it is usable (Audacity or stealth); Sinister
# Strike otherwise, waiting for its Energy.
when knows(185763) and knows(381846) and ready(185763) and in_combat and affordable(185763) and has_aura(195627) and (power(4) <= max_power(4) - 4 or aura_charges(195627) >= 6 or self_aura_remaining(195627) < 2000) -> cast 185763
when knows(185763) and not knows(381846) and ready(185763) and in_combat and affordable(185763) and has_aura(195627) and power(4) <= max_power(4) - 2 -> cast 185763
when knows(8676) and ready(8676) and in_combat and affordable(8676) and (has_aura(386270) or has_aura(1784) or has_aura(11327)) -> cast 8676
when knows(193315) and ready(193315) and in_combat and affordable(193315) -> cast 193315
when knows(185763) and not knows(381846) and ready(185763) and in_combat and affordable(185763) and has_aura(195627) -> cast 185763
