strategy native
spec 260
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
# Cloak of Shadows 31224 on the bot's own deadly projection ahead of Evasion (a magic leech such as Feast of Misery is not
# dodged); Rq8vjW6TXLaMwYPA#1 Outlaw casts Cloak 6, Evasion 6, Feint 57 and Crimson Vial 9 times.
# Feint 1966 on the bot's own deadly projection first (it comes back in 15 s, so the defensive lane spends it before Cloak and
# Evasion): The Hoardmonger's Ravenous Bellow is an area hit, and the +24 reference Outlaw Feints at each of its six bellows.
include _kits/defend_deadly.dsl 1966 10
include _kits/defend_deadly.dsl 31224 58
include _kits/defend_deadly.dsl 5277 21
include _kits/defend_hp.dsl 5277 21 35
# Feint 1966 while the tank draws a chained gather and creatures attack the rogue (the tagger brings its tags to the stand:
# the +24 reference Outlaw, Rq8vjW6TXLaMwYPA#1, Feints 3.4 s before its first stand), or on a hurt rogue.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and ((pull_gather == 1 and attackers >= 2) or self_hp_pct <= 50) -> cast 1966
# Feint on a party-wide hit on its way that lands on the rogue (it is projected to lose 20 percent of its health within 3 s
# while three or more members other than the tank are projected to lose 20 percent within 4 s: an area cast with its ticks,
# a channel's or an aura's ticks, Feast of Misery), in a party (under 10 members): the reference Outlaw (Rq8vjW6TXLaMwYPA#1,
# +24) Feints 57 times in the run, at a Feast of Misery's first tick.
when in_combat and knows(1966) and ready(1966) and not has_aura(1966) and affordable(1966) and group_members < 10 and projected_loss_pct(3000) >= 20 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 3 -> cast 1966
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
# Single-target priority after SimulationCraft's midnight Outlaw list. Combo points are power(4); energy is power(3).
# Roll the Bones 1214909 lands on one set aura: One of a Kind 1214933, Double Trouble 1214934, Triple Threat 1214935, Jackpot 1214937.
# Cooldowns: Adrenaline Rush, Blade Flurry at 2+ targets, Roll the Bones when no set is up or to raise One of a Kind or
# Double Trouble with Loaded Dice 256171, Keep It Rolling only on Triple Threat or Jackpot, the sets it keeps (the +24
# reference Outlaw, Rq8vjW6TXLaMwYPA#1, rolls Jackpot with Loaded Dice and keeps it 0-125 s with Keep It Rolling at 1.3
# and 54.9 s after the roll: Jackpot on 95% of its hits), Blade Rush on cooldown also inside Adrenaline Rush (the
# reference's Blade Rush every 7-12 s through its Adrenaline Rushes), Preparation.
# Tricks of the Trade 1224098 stays on the party tank (an hour-long threat redirect; the reference recasts it on the
# Brewmaster nine times a run, before the pull and whenever it fell off) and Slice and Dice 315496 is cast before the pull
# (the reference: 99% uptime from three casts). A rogue whose spellbook holds only the older Tricks of the Trade 57934
# (a 30 s redirect) casts it on the tank on cooldown in combat.
when knows(1224098) and ready(1224098) and group_tank and not target_aura(1224098) -> cast 1224098 group_tank
when knows(57934) and not knows(1224098) and ready(57934) and group_tank and in_combat and not target_aura(57934) -> cast 57934 group_tank
when knows(315496) and ready(315496) and not in_combat and not movement_is_mounted and is_in_instance and not has_aura(315496) and affordable(315496) -> cast 315496
# Adrenaline Rush 13750 waits while the party's tank draws a chained gather (`pull_gather` 1): the reference Outlaw casts it
# 1.9 s into its first stand (Rq8vjW6TXLaMwYPA#1, +24).
when knows(13750) and ready(13750) and in_combat and victim and pull_gather != 1 and not has_aura(13750) -> cast 13750
when knows(13877) and ready(13877) and in_combat and not has_aura(13877) and target_enemies_within(8) >= 2 -> cast 13877
when knows(1214909) and ready(1214909) and in_combat and victim and not has_aura(1214933) and not has_aura(1214934) and not has_aura(1214935) and not has_aura(1214937) -> cast 1214909
when knows(1214909) and ready(1214909) and in_combat and victim and (has_aura(1214933) or has_aura(1214934)) and has_aura(256171) -> cast 1214909
when knows(381989) and ready(381989) and in_combat and (has_aura(1214935) or has_aura(1214937)) -> cast 381989
when knows(271877) and ready(271877) and in_combat and victim -> cast 271877 victim
when knows(1277933) and ready(1277933) and in_combat and cd_remaining(13750) > 30000 and cd_remaining(315341) > 0 and cd_remaining(51690) > 0 -> cast 1277933
# The Outlaw 12.1 class set 4-piece's 1301405 makes the next Dispatch free at the maximum combo points: spend it first.
when knows(2098) and ready(2098) and in_combat and victim and has_aura(1301405) -> cast 2098
# Finishers at one below the combo point cap: Between the Eyes, Killing Spree, Dispatch (Eviscerate without Dispatch).
when knows(315341) and ready(315341) and in_combat and affordable(315341) and power(4) >= max_power(4) - 1 -> cast 315341
when knows(51690) and ready(51690) and in_combat and victim and affordable(51690) and power(4) >= max_power(4) - 1 -> cast 51690 victim
when knows(2098) and ready(2098) and in_combat and affordable(2098) and power(4) >= max_power(4) - 1 -> cast 2098
when knows(196819) and ready(196819) and in_combat and affordable(196819) and not knows(2098) and power(4) >= max_power(4) - 1 -> cast 196819
# Deft Maneuvers 381878 makes Blade Flurry's initial strike a builder (a combo point per enemy struck): cast it on cooldown
# below the finisher threshold, also on one target (Restless Blades keeps its cooldown short).
when knows(13877) and knows(381878) and ready(13877) and in_combat and target_enemies_within(8) >= 1 and power(4) <= max_power(4) - 2 -> cast 13877
# Builders: Pistol Shot spends Opportunity 195627 while its shots fit under the combo point cap; Ambush
# only while it is usable (Audacity or stealth); Sinister Strike otherwise.
when knows(185763) and ready(185763) and in_combat and affordable(185763) and has_aura(195627) and power(4) <= max_power(4) - 2 -> cast 185763
when knows(8676) and ready(8676) and in_combat and affordable(8676) and (has_aura(386270) or has_aura(1784) or has_aura(11327)) -> cast 8676
when knows(193315) and ready(193315) and in_combat and affordable(193315) -> cast 193315
when knows(185763) and ready(185763) and in_combat and affordable(185763) and has_aura(195627) -> cast 185763
