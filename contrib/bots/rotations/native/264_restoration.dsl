strategy native
spec 264
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
include _kits/lust.dsl 2825 80000000
include _kits/lust.dsl 32182 80000000

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/prekey_potion.dsl
include _shared/trinkets.dsl
include _shared/leaving_shaman.dsl
# Spirit Walk ends a root.
include _kits/break_root.dsl 58875

# step 0: 57994 Wind Shear
include _kits/kick.dsl 57994 12
# step 1: 108271 Astral Shift
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# `_kits/defend_deadly.dsl` with the bounds of a chained gather, given with the party row below.
when knows(108271) and self_level >= 42 and ready(108271) and in_combat and self_deadly and not has_aura(108271) and (pull_gather != 1 or self_hp_pct <= 50) and (stand_ms <= 0 or self_hp_pct <= 60) and not defensive_held -> cast 108271 self
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 108271 108271 60
include _kits/defend_hp.dsl 108271 42 35
# In a party (under 10 members) Astral Shift also on the bot's own projection: its projected loss within 2.5 s at 50 percent of
# its health or more, or its projected health at 35 percent or less (the projection counts the bleeds ticking on it, the
# casts and swings on it), so a stand's Razor Dive ticks and Feast of Misery are met before its health drops. Also at the start of
# periodic damage that nobody will dispel and that would leave a quarter of its health or less at its end (`aura_lowest_pct`).
# While the tank draws a chained gather (`pull_gather` 1) it waits for half health: its 120 s cooldown belongs to the stand. In the
# stand (`stand_ms`) the projection spends it at 60 percent health or less: the first hit on the whole party meets the healer near
# full health with a group cooldown on it, the next one 25 s later meets it hurt.
when knows(108271) and ready(108271) and (in_combat or (aura_loss_pct(0) > 0 and aura_lowest_pct <= 25)) and group_members < 10 and not has_aura(108271) and (projected_loss_pct(2500) >= 50 or projected_hp_pct <= 35 or aura_lowest_pct <= 25) and (pull_gather != 1 or self_hp_pct <= 50) and (stand_ms <= 0 or self_hp_pct <= 60) and not defensive_held -> cast 108271 self
# Earth Elemental 198103 with Primordial Bond 1279819 (15 percent more maximum health while it stands, no taunt) in a boss's fight while Astral
# Shift is not up. Without the talent the elemental taunts, which is the tank's part.
when knows(198103) and knows(1279819) and ready(198103) and in_combat and encounter_in_progress and group_members < 10 and not has_aura(108271) and not has_aura(381755) and (self_deadly or self_hp_pct <= 40) and not defensive_held -> cast 198103 self
# A healing potion in a party (under 10 members) ahead of the hit that kills: at half health or less with a projected loss
# within 2.5 s of all the health left (`_shared/recovery.dsl` drinks one below 25 percent health). The two share the potion
# cooldown. Astral Shift standing does not raise the loss the potion waits for: the projection already takes its 40 percent off
# every hit that is taken before it ends (`BotTakenRule`), so a hit it carries alone takes no potion.
# In an encounter the loss has to come within a second: the hits after a party-wide one are outhealed more often than not, and the
# one potion of the fight is missing at the hit that kills.
when in_combat and group_members < 10 and self_hp_pct <= 50 and projected_loss_pct(2500) >= self_hp_pct and (not encounter_in_progress or projected_loss_pct(1200) >= self_hp_pct) -> use_item heal_potion
# Spiritwalker's Grace 79206 (off the global cooldown, castable while casting; Shaman spells cast while moving for its
# duration) in a party (under 10 members) when the bot walks while it is at 60 percent or less, or a member is at 40 percent
# or less: the heal on itself (or that member) that follows is cast on the move. The reference Restoration
# (Rq8vjW6TXLaMwYPA#1, +24) casts it 5 times in route pulls 1-10, each while walking at 33-76 percent of its own health
# (four at 59 or less), a heal on itself 0.2-0.4 s after; at its first stand 11.0 s in, at 33 percent.
when knows(79206) and ready(79206) and in_combat and group_members < 10 and is_moving and not has_aura(79206) and (self_hp_pct <= 60 or count(party_members, alive and hp_pct <= 40) >= 1) -> cast 79206 self
# Item 1033: Spirit Link Totem when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
# Spirit Link Totem 98008 evens the health of the members within 10 yd of it: it goes where its circle holds the lowest
# member and the most others, and is kept while that is one member alone. The rows below are the `group_cd` kits' with that spot.
when knows(98008) and ready(98008) and deadly_count >= group_cooldown_members and not group_cooldown_claimed and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# And for the tank alone when its next seconds kill it and half its health is gone: the health of the members beside it carries it over a volley of its pack.
when knows(98008) and ready(98008) and in_combat and group_members < 10 and pull_gather != 1 and any(party_members, alive and role == tank and distance <= 40 and hp_pct <= 50 and deadly) and not group_cooldown_claimed and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# Healing Tide Totem 108280 the same way, the next window's group cooldown (Rq8vjW6TXLaMwYPA#1 Restoration casts Spirit Link
# Totem 6 and Healing Tide Totem 8 times).
include _kits/group_cd.dsl 108280
# In a party (under 10 members) no stand puts three members under the deadly floor (only the tank under the pack is): Healing
# Tide Totem when the party's projected health loss within 6 s sums to 260 percent of a member's health, Spirit Link Totem at
# 220 percent, the next window (every source on the health scale: the tank's Stagger and absorbs, the arriving pack, bleeds).
include _kits/group_cd_party.dsl 108280 260
when knows(98008) and ready(98008) and in_combat and group_members < 10 and pull_gather != 1 and party_incoming_pct(6000) >= 220 and not group_cooldown_claimed and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# The instance controller's sequence plan: the raid cooldown its order names, issued shortly before the planned
# raid damage window (assigned_group_cooldown_spell); group_cooldown_claimed lets the order's holder through.
include _kits/group_cd_assigned.dsl 108280
when assigned_group_cooldown_spell == 98008 and ready(98008) and not group_cooldown_claimed and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# A raid cooldown on the raid's damage taken: an encounter's raid damage event (raid_cooldown_window, the boss
# timeline's window after the event), or five or more members at 70 percent or less in a raid of ten or more
# (a boss's raid-wide damage over time, as raid healers press theirs once its stacks have built up), one per window (party claim).
include _kits/group_cd_raid.dsl 108280 70 5
when knows(98008) and ready(98008) and in_combat and group_members >= 10 and (raid_cooldown_window or count(party_members, hp_pct <= 70) >= 5) and not group_cooldown_claimed and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# The throughput cooldowns, unclaimed: Healing Tide Totem and Ascendance 114052 on four or more members at 85 percent
# or less in a raid of ten or more (Nature's Swiftness 378081 is in the heal priority below).
when knows(108280) and ready(108280) and in_combat and group_members >= 10 and count(party_members, hp_pct <= 85) >= 4 -> cast 108280
when knows(114052) and ready(114052) and in_combat and group_members >= 10 and not has_aura(114052) and count(party_members, hp_pct <= 85) >= 4 -> cast 114052 self
# An aura that still takes 40 percent of a member's health or more (Cryo Surge 1239860, Glacial Torment 1235549) goes first: one
# global cooldown ends a loss no single heal answers.
include _kits/dispel_heavy.dsl 77130 40
# In a party (under 10 members) an endangered member comes first, ahead of the dispels, the totems, the healer's own
# upkeep and Chain Heal: a member projected to die within the look-ahead, or at 80 percent or less and projected at 20 or
# less, or at 50 percent or less and projected at 35 or less. The projection is borne out most in those bands; at higher
# health it seldom is. A magic or curse debuff whose own ticks hurt that member is dispelled first (Purify Spirit removes
# both); a debuff that only weakens waits, and the controller asks again. With three or more endangered Chain Heal reaches
# them together. Otherwise Healing Wave, whose hit on its target is the largest direct heal, on the endangered member with
# the least health; it consumes a ready Nature's Swiftness.
when knows(77130) and ready(77130) and in_combat and group_members < 10 and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)) and (dispellable_dot(1) or dispellable_dot(2))) -> cast 77130 lowest_hp(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)) and (dispellable_dot(1) or dispellable_dot(2)))
# Nature's Swiftness 378081 first, off the global cooldown: the Healing Wave below takes it, so the largest direct heal lands at
# once instead of after its cast, and the Stormstream Totem it grants is the next heal. The burst plan keeps it for its next hit unless
# a member is at 80 percent or less: that one dies before the planned hit comes.
when knows(378081) and ready(378081) and in_combat and group_members < 10 and not has_aura(378081) and (not burst_waits(378081) or group_lowest_hp_pct <= 80) and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 378081 self
# The instant heals go first: a granted Stormstream Totem (its Stormswell reaches the injured members), Riptide, then Unleash
# Life, whose bonus the Chain Heal or Healing Wave after it takes (no Riptide in between). None of them takes a ready Nature's Swiftness.
when knows(5394) and has_aura(1267089) and in_combat and group_members < 10 and not has_aura(378081) and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 5394 self
when knows(61295) and ready(61295) and in_combat and group_members < 10 and not has_aura(73685) and not has_aura(378081) and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 61295 lowest_hp(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)))
when knows(73685) and ready(73685) and in_combat and group_members < 10 and not has_aura(378081) and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 73685 lowest_hp(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)))
when knows(1064) and ready(1064) and in_combat and group_members < 10 and not has_aura(378081) and count(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) >= 3 -> cast 1064 lowest_hp(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)))
when knows(8004) and ready(8004) and in_combat and group_members < 10 and any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 8004 lowest_hp(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35)))
# The controller's dispel order (BotDispelPlan): the application and the dispeller are the board's; the rows below are the walk of a bot with no order.
include _kits/dispel_assigned.dsl 77130
# Poison Cleansing Totem 383013: the same order names it with two or more members poisoned within 30 yd (`BotDispelPlan::GroupCures`).
include _kits/dispel_assigned.dsl 383013
# The healer's dispel (Purify Spirit) on a party member carrying a debuff it removes; an encounter's carried aura waits
# for its drop spot (BotEncounter::DispelHeld).
when knows(77130) and ready(77130) and in_combat and dispel_magic_curse -> cast 77130 dispel_magic_curse
# Ahead of a hit on the whole party (`party_hit_ms(25)`: the next ability that takes a quarter or more of the maximum health of two
# members other than the tank, seen up to 6 s before its cast ends), in a party (under 10 members): Ancestral Vigor 207400 (10
# percent more maximum health for 10 s, from the shaman's Chain Heal, Healing Wave and Riptide's first heal; talent 207401) on
# every member, whatever its health, until none is without it or has less than 4 s of it left: Chain Heal for two or more, Riptide
# for one or while the bot walks, never a Chain Heal for one member, which costs nearly three Riptides. The reference Restoration (Rq8vjW6TXLaMwYPA#1, +24) lands a Chain Heal 1 to 8 s before each
# such hit. Then Riptide on the members with none, so its heal over time runs under
# the hit's ticks. The damage rows below hold from the same moment until the hit's last tick.
# The hit is one that takes 15 percent or more at once (`party_hit_ms(25, 15)`): ten percent more health is worth a paid heal against a strike,
# not against ticks of 6 to 8 percent (Frozen Tempest, Rumbling Ward), which the running heals make good. The Riptide for its heal over time
# answers ticks as well while the mana stands near full.
when knows(207401) and knows(1064) and ready(1064) and in_combat and not is_moving and self_mana_pct >= 10 and group_members < 10 and party_hit_ms(25, 15) >= 0 and party_hit_ms(25, 15) <= 7000 and count(party_members, alive and distance <= 40 and not has_my_aura(207400, 4000)) >= 2 -> cast 1064 lowest_hp(party_members, alive and distance <= 40 and not has_my_aura(207400, 4000))
when knows(207401) and knows(61295) and ready(61295) and in_combat and self_mana_pct >= 10 and group_members < 10 and party_hit_ms(25, 15) >= 0 and party_hit_ms(25, 15) <= 7000 and any(party_members, alive and distance <= 40 and not has_my_aura(207400, 4000)) and (is_moving or count(party_members, alive and distance <= 40 and not has_my_aura(207400, 4000)) == 1) and (not has_aura(73685) or is_moving or not any(party_members, alive and distance <= 40 and hp_pct <= 90)) -> cast 61295 lowest_hp(party_members, alive and distance <= 40 and not has_my_aura(207400, 4000))
when knows(61295) and ready(61295) and in_combat and self_mana_pct >= 10 and group_members < 10 and party_hit_ms(25) >= 0 and party_hit_ms(25) <= 7000 and (self_mana_pct >= 80 or party_hit_ms(25, 15) >= 0) and any(party_members, alive and role != tank and distance <= 40 and not has_my_aura(61295)) and (not has_aura(73685) or is_moving or not any(party_members, alive and distance <= 40 and hp_pct <= 90)) -> cast 61295 lowest_hp(party_members, alive and role != tank and distance <= 40 and not has_my_aura(61295))
# Self buffs, kept up out of combat too: Water Shield 52127; with Instinctive Imbuements 1270350 its cast also applies the
# weapon imbuements (Earthliving Weapon 382021) and, with Elemental Orbit 383010, Earth Shield 383648 on the shaman, so it is
# recast when one of those is missing. Without the talent Earthliving Weapon and the self Earth Shield are cast on their own
# (Earth Shield 974 on the shaman becomes 383648 with Elemental Orbit).
when knows(52127) and self_level >= 12 and ready(52127) and not own_aura_up(52127) -> cast 52127
when knows(52127) and knows(1270350) and ready(52127) and ((knows(382021) and not own_aura_up(382021) and not weapon_imbued(382021)) or (knows(383010) and knows(974) and not has_aura(383648))) -> cast 52127
when knows(382021) and not knows(1270350) and self_level >= 10 and ready(382021) and not own_aura_up(382021) and not weapon_imbued(382021) -> cast 382021
when knows(974) and knows(383010) and not knows(1270350) and ready(974) and not has_aura(383648) -> cast 974 self
when knows(457481) and self_level >= 10 and ready(457481) and not own_aura_up(457481) and not weapon_imbued(457481) -> cast 457481
# Group buffs: Earth Shield 974 on the tank (the second Earth Shield with Elemental Orbit), Skyfury 462854 on the group
# (a cast on a party or raid member covers every member).
when knows(974) and ready(974) and group_tank and not target_aura(974) -> cast 974 group_tank
when knows(462854) and self_level >= 16 and ready(462854) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(462854)) and not weapon_imbued(462854) and not poison_class_up(462854) and not heal_not_needed(462854) and not dot_still_running(462854) -> cast 462854
# Totemic Projection 108287 (off the global cooldown, 10 s cooldown, 40 yd): when the Surging Totem's 11 yd rain holds fewer
# than 5 raid members and a cluster of 5 or more stands in range, the totems move onto it (the reference player
# YrXcwT3CxzbGtPQg#1 projects its first Surging Totem 1.7 s after the drop).
when knows(108287) and ready(108287) and in_combat and group_members >= 10 and own_summon_allies(225409, 11) >= 0 and own_summon_allies(225409, 11) < 5 and ally_cluster_count(11, 40) >= 5 -> cast_at 108287 at ally_cluster(11, 40)
# In a party (under 10 members) the Surging Totem stays where it was dropped while the fight moves (The Hoardmonger
# relocates every few seconds and the party chases it 20-55 yd): when the totem stands more than 8 yd from the bot's
# victim, the totems move onto the victim, so the Healing Rain pulses keep striking it with Acid Rain and healing the
# melee around it (the reference Restoration Rq8vjW6TXLaMwYPA#1 casts Totemic Projection 9 times beside its 8 Surging
# Totems in the 236 s Hoardmonger fight).
# Not while the tank draws a chained gather (`pull_gather` 1): the rain's Acid Rain strikes enemies outside the party's fight too,
# and the ones the tank draws past the totem before its first hit turn on a member. The +22 to +25 reference Restorations project
# the totem at the stand, never during a draw.
when knows(108287) and ready(108287) and in_combat and group_members < 10 and pull_gather != 1 and victim and own_summon_distance(225409) > 8 -> cast_at 108287 at victim
# Nature's Swiftness 378081 ahead of the heal priority: the spell after the activation is its consumer (a Riptide or
# Stormstream Totem in between would consume it, as every Nature spell its modifiers touch does).
# Nature's Swiftness 378081 (the next healing or damaging Nature spell instant and free; its cooldown starts when that spell
# consumes it, and the consuming spell grants a Stormstream Totem): activated when a Chain Heal target (3 members at 90
# percent) or a Healing Wave target (a member at 80 percent) exists, and consumed at once by that heal. When it has stood
# ready for 30 s of combat with no heal target, Lightning Bolt (Chain Lightning on 2+ enemies) consumes it, so the
# cooldown does not sit unused (the reference player YrXcwT3CxzbGtPQg#1 consumes its one Nature's Swiftness with Healing Wave).
# While the party's tank draws a chained gather (`pull_gather` 1) Nature's Swiftness waits for the stand unless a member is
# at half health; at the stand (`stand_ms`) it opens the healer's cooldowns in the reference Restoration's order at its first
# stand (Rq8vjW6TXLaMwYPA#1, +24): Nature's Swiftness, the Stormstream Totem it grants, Surging Totem at the tank once the
# pack has closed on it (`pull_gather` 0, below). Astral Shift 108271 has no row of the stand: its 120 s cooldown is kept
# for a projected hit (step 1).
when knows(378081) and ready(378081) and in_combat and stand_ms > 0 and not has_aura(378081) -> cast 378081 self
when knows(378081) and ready(378081) and in_combat and not has_aura(378081) and (pull_gather != 1 or count(party_members, hp_pct <= 50) >= 1) and (count(party_members, hp_pct <= 90) >= 3 or count(party_members, hp_pct <= 80) >= 1) -> cast 378081 self
when knows(378081) and ready_ms(378081) >= 30000 and not has_aura(378081) and victim and pull_gather != 1 and count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0 and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 378081 self
when has_aura(378081) and knows(1064) and count(party_members, hp_pct <= 90) >= 3 and target_hp_pct <= 90 -> cast 1064 party_member
when has_aura(378081) and knows(8004) and target_hp_pct <= 80 -> cast 8004 party_member
when has_aura(378081) and knows(188443) and victim and target_enemies_within(10) >= 2 and count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0 and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 188443 victim
when has_aura(378081) and knows(188196) and victim and count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0 and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 188196 victim
# The heal priority (Wowhead / Icy Veins / Method raid healing): every Stormstream Totem grant, Riptide on cooldown,
# Nature's Swiftness, Surging Totem kept down, Healing Stream Totem on cooldown, then Chain Heal or Healing Wave.
# Stormstream Totem 1267068: a Riptide or Nature's Swiftness grant (the override 1267089 on Healing Stream Totem) is cast
# at once, whether or not a Healing Stream Totem charge is ready; the button resolves to the override.
# While the tank draws a chained gather it waits for the stand unless a member is at half health: its Chain Heal (Lively Totems)
# can place the class set's Healing Rain at the tank, whose Acid Rain strikes the creatures standing by its walk. The +24
# reference Restoration's first totem of the first gather is the stand's.
# In a party a totem due in the last seconds before a party-wide hit waits until its first pulse comes with the hit.
# In a party the grant is kept for hurt members, as the logged Restoration Shamans do (their lowest member stands at 62 to 69 percent, the second at 76
# to 84): its Stormswell and its Lively Totems Chain Heal land at once and are lost on full health. It lasts 60 s and holds two; the second one, or
# one about to end, goes out whatever the party's health.
when knows(5394) and has_aura(1267089) and in_combat and (pull_gather != 1 or count(party_members, hp_pct <= 50) >= 1) and not (group_members < 10 and party_hit_ms(25) > 1200 and party_hit_ms(25) <= 6000) and (group_members >= 10 or count(party_members, alive and distance <= 40 and hp_pct <= 80) >= 2 or any(party_members, alive and distance <= 40 and hp_pct <= 65) or aura_stacks(1267089) >= 2 or self_aura_remaining(1267089) <= 8000) -> cast 5394 self
# In a party (under 10 members) while the tank draws a chained gather (`pull_gather` 1), Riptide on the tank when it carries
# none: the reference Restoration (Rq8vjW6TXLaMwYPA#1, +24) puts Riptide on its tank at full health 14 s before the stand and
# again 1.2 s before it, so the heal over time is running when the pack lands.
when knows(61295) and ready(61295) and group_members < 10 and pull_gather == 1 and group_tank and not target_aura(61295) -> cast 61295 group_tank
# At a party's guide stand (`stand_ms`), Surging Totem at the tank as it stops (the reference Restoration Rq8vjW6TXLaMwYPA#1,
# +24, drops it as its tank stops at its first stand and at route pull 10). The heal rows below pick members by their
# projected health on the health scale: the Brewmaster's Stagger ticks after the Purifying Brew it has ready, its physical
# and magic health shares and its own heals hold its projection near its health 2.5 s later, so a Staggering tank at 90
# percent or more stays out of the 85/90 bands (the reference casts 7 heals on its tank in those 30 s).
when knows(444995) and ready(444995) and not has_aura(462488) and in_combat and group_members < 10 and stand_ms > 0 and self_mana_pct >= 15 and group_tank -> cast_at 444995 at group_tank
# A party-wide hit on its way (two or more members other than the tank projected to lose 20 percent of their health
# within 4 s: an area cast in progress with its ticks, a channel's or an aura's ticks already on them, such as Spirit of
# Hunger's Feast of Misery, 5 ticks on every player within 60 yd), in a party (under 10 members): Healing Stream Totem at
# once, then Healing Wave on the healer itself at 70 percent or less, then Chain Heal on the member projected lowest, ahead of
# the other self heals and the single-target bands; Spirit Link
# Totem once two members are at 60 percent or less while the hit still lands. The reference Restoration (Rq8vjW6TXLaMwYPA#1,
# +24) drops Healing Stream Totem at the Feast of Misery cast or its first tick in all four, casts Chain Heal 1-4 times and
# Healing Wave 0-2 times in each Feast's 5 s (61 percent of its first stand's healing on itself), and Spirit Link Totem at
# the third tick of one Feast.
when knows(5394) and ready(5394) and in_combat and group_members < 10 and self_mana_pct >= 10 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and (not has_aura(1267089) or count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 2) and not (party_hit_ms(25) > 1200 and party_hit_ms(25) <= 6000) -> cast 5394 self
when knows(98008) and ready(98008) and in_combat and group_members < 10 and not group_cooldown_claimed and count(party_members, alive and hp_pct <= 60 and distance <= 40) >= 2 and count(party_members, alive and role != tank and projected_loss_pct(3000) >= 20) >= 2 and ally_link_count(10, 40) >= 2 -> cast_at 98008 at ally_link(10, 40)
# Three or more members at 85 percent or less: Riptide on one without it, Unleash Life, then Chain Heal, ahead of every Healing Wave for one of them. Its five
# hits heal the party for more than a Healing Wave does (the guides: any situation with at least three injured targets favors Chain Heal). A member at 35
# percent or less has its own heal first.
when knows(1064) and knows(61295) and ready(61295) and in_combat and group_members < 10 and self_mana_pct >= 30 and not has_aura(73685) and not has_aura(378081) and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 3 and any(party_members, alive and distance <= 40 and hp_pct <= 85 and not has_my_aura(61295)) -> cast 61295 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 85 and not has_my_aura(61295))
when knows(1064) and knows(73685) and ready(73685) and in_combat and group_members < 10 and self_mana_pct >= 30 and not has_aura(378081) and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 3 -> cast 73685 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 85)
when knows(1064) and ready(1064) and in_combat and group_members < 10 and self_mana_pct >= 30 and (not encounter_in_progress or self_mana_pct >= 50 or mana_budget_pct >= 90) and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 3 and count(party_members, alive and distance <= 40 and hp_pct <= 35) == 0 -> cast 1064 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 85)
when knows(8004) and ready(8004) and in_combat and group_members < 10 and (self_hp_pct <= 70 or (self_hp_pct <= 90 and projected_hp_pct <= 70)) and (self_hp_pct <= 50 or count(party_members, alive and not is_self and (hp_pct <= 35 or (role != tank and projected_loss_pct(5000) >= hp_pct)) and distance <= 40) == 0) -> cast 8004 self
# In a party's encounter the lowest member at 60 percent or less gets Healing Wave ahead of every Chain Heal: it heals that
# member about twice as much for half the mana, and a dungeon boss fight outlasts a mana pool spent on Chain Heal.
when knows(8004) and ready(8004) and in_combat and group_members < 10 and encounter_in_progress and any(party_members, alive and distance <= 40 and role != tank and hp_pct <= 60) -> cast 8004 lowest_hp(party_members, alive and distance <= 40 and role != tank and hp_pct <= 60)
# Chain Heal is paid for health that is gone: two members at 85 percent or less, not two members about to be hit. On members near full
# health it restores little for the mana. The logged Restoration Shamans begin the Chain Heals they pay for with the second lowest member at
# 81 to 83 percent (medians of two of three keys) and cast 2.3 to 2.9 a minute; the other Chain Heals of a log are the free ones of Lively
# Totems 445034. Under half its mana the healer leaves two hurt members to Healing Wave, which costs about half as much.
when knows(1064) and self_level >= 10 and ready(1064) and in_combat and group_members < 10 and mana_budget_pct >= 100 and self_mana_pct >= 50 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 2 and target_projected_hp_pct <= 95 -> cast 1064 party_member
# In a party (under 10 members) the healer heals itself first at 70 percent or less, or while its own projection falls under
# 70 percent (the bleeds ticking on it count: Razor Dive 1238439 from the Keen-Eyed Strikers) and it is at 90 percent or
# less, unless another member is at 35 percent or less, or, the tank aside, loses all its health within 5 s, while the healer stands above 50 percent: the reference Restoration
# (Rq8vjW6TXLaMwYPA#1, +24) stands at 68 percent (median) through its first stand and casts 11 of its 22 heals there on
# itself (Chain Heal, Healing Wave, Riptide, Unleash Life); over route pulls 1-10 its Healing Waves on itself land at
# 59-87 percent of its health, and at 50-70 percent it heals itself with 14 of its 42 casts, the rest going to members
# lower than it (`ref-heal-picks.txt`).
when knows(61295) and ready(61295) and in_combat and group_members < 10 and (self_hp_pct <= 70 or (self_hp_pct <= 90 and projected_hp_pct <= 70)) and not has_aura(61295) and (self_hp_pct <= 50 or count(party_members, alive and not is_self and (hp_pct <= 35 or (role != tank and projected_loss_pct(5000) >= hp_pct)) and distance <= 40) == 0) -> cast 61295 self
when knows(73685) and ready(73685) and in_combat and group_members < 10 and (self_hp_pct <= 70 or (self_hp_pct <= 85 and projected_hp_pct <= 70)) and (self_hp_pct <= 50 or count(party_members, alive and not is_self and (hp_pct <= 35 or (role != tank and projected_loss_pct(5000) >= hp_pct)) and distance <= 40) == 0) -> cast 73685 self
when knows(1064) and ready(1064) and in_combat and group_members < 10 and mana_budget_pct >= 100 and (self_hp_pct <= 70 or (self_hp_pct <= 90 and projected_hp_pct <= 70)) and count(party_members, alive and not is_self and hp_pct <= 90 and distance <= 40) >= 1 and (self_hp_pct <= 50 or count(party_members, alive and not is_self and (hp_pct <= 35 or (role != tank and projected_loss_pct(5000) >= hp_pct)) and distance <= 40) == 0) -> cast 1064 self
# Item 1033: pre-Riptide: the first member projected to lose 15 percent of its health within Bot.Heal.LeadMs (item 995, from
# Discipline's Power Word: Shield row): casts, the melee on it and of the pack still walking in, and the bleeds on it. In a party a member
# above 90 percent health gets it under 80 percent mana only when it loses a quarter: a smaller loss is healed once it is there.
when knows(61295) and ready(61295) and (not has_aura(73685) or is_moving or not any(party_members, alive and distance <= 40 and hp_pct <= 90)) -> cast 61295 first(party_members, not has_aura(61295) and (projected_loss_pct(lead_absorb) >= 25 or (projected_loss_pct(lead_absorb) >= 15 and (hp_pct <= 90 or self_mana_pct >= 80 or group_members >= 10))))
# Riptide on cooldown, spread first: a member at 85 percent or less without the bot's Riptide, else one with it.
# While Unleash Life 73685 is up, a standing healer with a member at 90 percent or less keeps it for the Chain Heal or
# Healing Wave rows below, the larger heals: the Riptide rows outside an emergency wait (these and the two ahead of a party hit).
when knows(61295) and self_level >= 10 and ready(61295) and not target_aura(61295) and target_hp_pct <= 85 and (not has_aura(73685) or is_moving or not any(party_members, alive and distance <= 40 and hp_pct <= 90)) -> cast 61295 party_member
when knows(61295) and self_level >= 10 and ready(61295) and in_combat and target_hp_pct <= 85 and (not has_aura(73685) or is_moving or not any(party_members, alive and distance <= 40 and hp_pct <= 90)) -> cast 61295 party_member
# Unleash Life 73685 (heals, and the next Riptide/Chain Heal/Healing Wave heals 25% more, +20% with Earthen Accord
# 1271104, and casts 30% faster) right before a Chain Heal or Healing Wave in a party: the +24 reference Restoration
# (Rq8vjW6TXLaMwYPA#1) casts it on the hurt tank or melee before each, 2.3 a minute in route pulls 1-10.
when knows(73685) and ready(73685) and in_combat and group_members < 10 and (target_hp_pct <= 85 or (target_hp_pct <= 90 and target_projected_hp_pct <= 75) or target_projected_hp_pct <= 30) -> cast 73685 party_member
# In a party (under 10 members) with two or more members at 90 percent or less, Chain Heal takes the member projected below
# 60 percent ahead of the single-target Healing Wave: the reference Restoration (Rq8vjW6TXLaMwYPA#1, +24) casts Chain Heal 37,
# Healing Wave 17 and Riptide 27 in the Hoardmonger fight, where the tank's melee and the party-wide damage overlap.
# In a party Healing Wave first goes to a member other than the tank projected under 60 percent (the health-scale
# projection: a Razor Dive bleed's ticks count, the tank's Stagger and absorbs hold its projection up), or one that 5 s take to 20 percent
# or less: a bleed that kills in 8 s has to be healed against from its first ticks. A member above 90 percent health is healed for a
# projection of 30 percent or less only: a heal on full health is lost, and the projection seldom comes true there. Both ahead of the
# party_member rows below, which rank the tank first.
# The party filler (Wowhead Restoration guide: Chain Heal as much as mana allows when more than one target needs healing,
# Healing Wave for a single target or to conserve mana; the same during Ascendance, when Healing Wave always crits and Resurgence returns more than it costs). A
# member needs healing when it is at 85 percent or less, or at 90 percent or less and projected to lose 15 percent of its health within
# Chain Heal's 2.5 s cast (the projection counts the casts, swings, channels and periodic ticks on it); the healer counts as a member.
# Chain Heal on the member projected lowest while two or more need healing and the mana budget (`mana_budget_pct`: mana
# now plus the projected gain over the fight's projected time left, against the projected spend) holds; else the Healing
# Wave rows below.
when knows(114052) and ready(114052) and in_combat and group_members < 10 and not has_aura(114052) and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or projected_loss_pct(2500) >= 15)) >= 3 -> cast 114052 self
# Downpour 462603 (talent 462486): the button Healing Rain or Surging Totem becomes for a charge of 462488. Instant, five allies
# around each of the shaman's rains; a charge is held for three hurt members, so the rain rows leave the button alone while
# one is up.
when knows(462486) and has_aura(462488) and knows(444995) and ready(444995) and in_combat and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 3 -> cast 444995 self
when knows(462486) and has_aura(462488) and not knows(444995) and ready(73920) and in_combat and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 3 -> cast 73920 self
# While seven tenths of the mana are left, a member that loses a fifth of its health within 4 s counts as hurt beside one at 85 percent or less: two
# bleeds that run are two targets, and the logged Restoration Shamans pay for Chain Heal while they stay above six tenths of their mana. A member that 5 s
# take to 20 percent gets the Healing Wave below.
when knows(1064) and self_level >= 10 and ready(1064) and in_combat and group_members < 10 and not encounter_in_progress and not has_aura(114052) and mana_budget_pct >= 100 and self_mana_pct >= 70 and any(party_members, alive and distance <= 40 and hp_pct <= 85) and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or (role != tank and projected_loss_pct(4000) >= 20))) >= 2 and not any(party_members, alive and role != tank and distance <= 40 and projected_loss_pct(5000) + 20 >= hp_pct) and target_projected_hp_pct <= 90 -> cast 1064 party_member
when knows(1064) and self_level >= 10 and ready(1064) and in_combat and group_members < 10 and not has_aura(114052) and mana_budget_pct >= 100 and self_mana_pct >= 50 and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or (hp_pct <= 90 and projected_loss_pct(2500) >= 15))) >= 2 and target_projected_hp_pct <= 90 -> cast 1064 party_member
when knows(1064) and self_level >= 10 and ready(1064) and in_combat and group_members < 10 and has_aura(114052) and mana_budget_pct >= 100 and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or (hp_pct <= 90 and projected_loss_pct(2500) >= 15))) >= 3 and target_projected_hp_pct <= 90 -> cast 1064 party_member
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members < 10 and any(party_members, role != tank and ((projected_hp_pct <= 60 and (hp_pct <= 90 or projected_hp_pct <= 30)) or projected_loss_pct(5000) + 20 >= hp_pct) and distance <= 40) -> cast 8004 first(party_members, role != tank and ((projected_hp_pct <= 60 and (hp_pct <= 90 or projected_hp_pct <= 30)) or projected_loss_pct(5000) + 20 >= hp_pct) and distance <= 40)
# Item 1033: top off with Healing Surge the member projected below 60 percent (item 1125: was 50).
when knows(8004) and ready(8004) and target_projected_hp_pct <= 59 and (group_members < 2 or group_members >= 10 or target_hp_pct <= 90 or target_projected_hp_pct <= 30) -> cast 8004 party_member
# Surging Totem 444995 (replaces Healing Rain) in a raid: on cooldown at the densest ally cluster within its 40 yd range
# (the member whose 11 yd Healing Rain circle holds the most raid members, 5 or more), else at the tank, so its Healing
# Rain heals six allies a pulse as the retail raid shaman's does (Wowhead / Icy Veins / Method: keep Surging Totem down at
# all times; the raid finder reference player YrXcwT3CxzbGtPQg#1 casts it 5 times in 156 s at 5-6 allies a pulse).
when knows(444995) and ready(444995) and not has_aura(462488) and in_combat and group_members >= 10 and self_mana_pct >= 15 and ally_cluster_count(11, 40) >= 5 -> cast_at 444995 at ally_cluster(11, 40)
when knows(444995) and ready(444995) and not has_aura(462488) and in_combat and group_members >= 10 and self_mana_pct >= 15 and group_tank -> cast_at 444995 at group_tank
# Surging Totem in a party (under 10 members): on cooldown at the tank in combat, whether or not anyone is hurt. Its Healing
# Rain heals the melee stack and, with Acid Rain 378443, strikes the enemies in it: the reference Restoration
# (Rq8vjW6TXLaMwYPA#1, +24) casts it 8 times in the 236 s Hoardmonger fight (every 25-34 s) and its Acid Rain 378597 is half
# of that player's damage there (32 hits/min). While the tank draws a chained gather (`pull_gather` 1) the totem waits for
# its stand and the pack closing on the tank (`pull_gather` 0): the reference places it (Totemic Projection, Surging Totem
# 122.5-122.7 s) as its tank stops at route pull 11, and 7.5 s into its first stand as the pack stands on its tank (the
# stand block above drops it as the tank stops).
when knows(444995) and ready(444995) and not has_aura(462488) and in_combat and group_members < 10 and self_mana_pct >= 15 and pull_gather == 0 and group_tank -> cast_at 444995 at group_tank
# Healing Rain on the most hurt member with 3+ at 90 percent or less (a shaman without Surging Totem), Healing Stream Totem
# and Surging Totem once two members are hurt, Chain Heal from 3 members at 90 percent, in a party from 80 percent mana up.
when knows(73920) and ready(73920) and not has_aura(462488) and in_combat and self_mana_pct >= 20 and not is_moving and count(party_members, hp_pct <= 90) >= 3 -> cast_at 73920 at lowest_friend
# Healing Stream Totem in combat in a party (the reference: 1.6 to 2.8 a minute; Water Totem Mastery, Totemic
# Momentum, Primal Catalyst, Splitstream, Quickstream and Lively Totems ride on it) for two hurt members or one at 70 percent, and once a
# second charge or 15 s of waiting would be lost; not while a Stormstream Totem is kept, which the button casts. In a raid once two members are hurt.
# During the draw of a chained gather it waits as the Stormstream Totem above does, and likewise before a party-wide hit.
when knows(5394) and ready(5394) and in_combat and self_mana_pct >= 15 and (pull_gather != 1 or count(party_members, hp_pct <= 50) >= 1) and ((group_members >= 10 and count(party_members, hp_pct <= 95) >= 2) or (group_members < 10 and not has_aura(1267089) and (charges(5394) >= 2 or ready_ms(5394) >= 15000 or count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 2 or any(party_members, alive and distance <= 40 and hp_pct <= 70)))) and not (group_members < 10 and party_hit_ms(25) > 1200 and party_hit_ms(25) <= 6000) -> cast 5394 self
when knows(444995) and ready(444995) and not has_aura(462488) and in_combat and self_mana_pct >= 15 and pull_gather == 0 and count(party_members, hp_pct <= 95) >= 2 -> cast 444995 self
when knows(1064) and self_level >= 10 and ready(1064) and (group_members >= 10 or (mana_budget_pct >= 100 and self_mana_pct >= 80)) and count(party_members, hp_pct <= 90) >= 3 and target_hp_pct <= 90 -> cast 1064 party_member
# Chain Lightning 188443 into a pack of three or more in a party, behind the Chain Heals for two hurt members: one member at three quarters of
# its health or more is left to Riptide, the totems and Unleash Life, as the logged Restoration Shamans do; a Healing Wave there mostly overheals.
# None while a member is lower or projected low, a member other than the tank is about to lose a quarter of its health, or a party-wide hit lands
# within the cast after it.
when knows(188443) and ready(188443) and in_combat and victim and group_members < 10 and self_mana_pct >= 20 and target_enemies_within(10) >= 3 and count(party_members, alive and hp_pct <= 75) == 0 and count(party_members, alive and projected_hp_pct < 60) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 25) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 4000) -> cast 188443 victim
# A Lava Burst 51505 that Lava Surge 77762 made instant takes one global cooldown and may go out on the move: the logged Restoration Shamans press it
# between their heals. It waits only for a member that is low, projected low, or about to lose a quarter of its health, and for a party-wide hit.
when knows(51505) and ready(51505) and has_aura(77762) and in_combat and victim and group_members >= 2 and group_members < 10 and self_mana_pct >= 20 and target_aura_remaining(188389) > 0 and count(party_members, alive and hp_pct <= 60) == 0 and count(party_members, alive and projected_hp_pct < 50) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 25) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 2500) -> cast 51505 victim
# In a party (under 10 members) Healing Wave goes to a hurt member other than the tank, the most hurt band first: the
# reference Restoration (Rq8vjW6TXLaMwYPA#1, +24) casts 20 of its 23 Healing Waves of route pulls 1-10 on itself and the
# damage dealers (the Razor Dive bleeds) and 3 on the Brewmaster, whose own heals (Celestial Fortune, Gift of the Ox)
# refill it; the tank takes Healing Wave from the projected-60% row above and from 70 percent below. The bands read the
# member's projected health (its 60 percent band is the row ahead of Chain Heal above); the 90 percent band also waits for
# the member to be at 85 percent or less (the reference's Healing Waves on its damage dealers land at 19-93 percent, median 64).
# In a party's encounter these top-up heals go out while the mana lasts to the boss's death (`mana_budget_pct`), like every Chain Heal: the
# rows above, for a member at 60 percent or projected under it, are paid in any case. Between the encounters they wait for 80 percent mana while
# nobody is at 75 percent health or less: totems, Riptides and the rain fill those members, and the next boss is pulled on the mana kept.
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members < 10 and ((encounter_in_progress and mana_budget_pct >= 100) or (not encounter_in_progress and (self_mana_pct >= 80 or any(party_members, alive and distance <= 40 and hp_pct <= 75)))) and any(party_members, role != tank and hp_pct <= 90 and projected_hp_pct <= 75 and distance <= 40) -> cast 8004 first(party_members, role != tank and hp_pct <= 90 and projected_hp_pct <= 75 and distance <= 40)
# On fewer enemies Flame Shock 470411 (its periodic aura is 188389), then Lava Burst 51505, which it makes a critical strike, on the same terms:
# ahead of the Healing Waves for a member that is not low.
when knows(470411) and ready(470411) and in_combat and victim and group_members >= 2 and group_members < 10 and self_mana_pct >= 20 and target_aura_remaining(188389) <= 5000 and target_hp_pct >= 15 and count(party_members, alive and hp_pct <= 75) == 0 and count(party_members, alive and projected_hp_pct < 60) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 25) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 4000) -> cast 470411 victim
when knows(51505) and ready(51505) and in_combat and victim and group_members >= 2 and group_members < 10 and self_mana_pct >= 20 and target_aura_remaining(188389) > 1500 and count(party_members, alive and hp_pct <= 75) == 0 and count(party_members, alive and projected_hp_pct < 60) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 25) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 4000) -> cast 51505 victim
# Chain Heal for two members at 85 percent or less rather than Healing Wave for one of them: more members, and the class set's Healing Rain
# under each, whose Condensation shields them. Members nearer to full health are left to Riptide, the totems and Healing Wave.
when knows(1064) and ready(1064) and in_combat and group_members >= 3 and group_members < 10 and mana_budget_pct >= 100 and self_mana_pct >= 50 and count(party_members, alive and distance <= 40 and hp_pct <= 85) >= 2 and target_hp_pct <= 90 -> cast 1064 party_member
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members < 10 and ((encounter_in_progress and mana_budget_pct >= 100) or (not encounter_in_progress and (self_mana_pct >= 80 or any(party_members, alive and distance <= 40 and hp_pct <= 75)))) and any(party_members, role != tank and hp_pct <= 85 and projected_hp_pct <= 90 and distance <= 40) -> cast 8004 first(party_members, role != tank and hp_pct <= 85 and projected_hp_pct <= 90 and distance <= 40)
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members < 10 and ((encounter_in_progress and mana_budget_pct >= 100) or (not encounter_in_progress and (self_mana_pct >= 80 or any(party_members, alive and distance <= 40 and hp_pct <= 75)))) and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or (hp_pct <= 90 and projected_loss_pct(2500) >= 15))) >= 1 and target_projected_hp_pct <= 90 -> cast 8004 party_member
# step 3: 8004 Healing Surge (Healing Wave 77472 for Restoration) - item 1125: the tank under a pack is healed from 80
# percent, not 60; in a party from 70 percent (the rows above take the other members).
when knows(8004) and self_level >= 4 and ready(8004) and target_hp_pct <= 80 and (group_members < 2 or group_members >= 10 or target_hp_pct <= 70) -> cast 8004 party_member
# In a party's fight a ready Riptide with nobody to heal goes to a member without one, the tank first: Undercurrent, Flow of the Tides and
# Deluge heal by the Riptides that run. Not while the tank draws a chained gather, and only while the mana
# stands near full: the logged shamans cast 3 to 8 Riptides a minute with nobody hurt, less than its charges allow.
when knows(61295) and ready(61295) and in_combat and group_members >= 2 and group_members < 10 and pull_gather != 1 and self_mana_pct >= 80 and mana_budget_pct >= 100 and not has_aura(378081) and group_tank and any(party_members, alive and role == tank and distance <= 40 and not has_my_aura(61295)) -> cast 61295 group_tank
when knows(61295) and ready(61295) and in_combat and group_members >= 2 and group_members < 10 and pull_gather != 1 and self_mana_pct >= 80 and mana_budget_pct >= 100 and not has_aura(378081) and any(party_members, alive and distance <= 40 and not has_my_aura(61295)) -> cast 61295 lowest_hp(party_members, alive and distance <= 40 and not has_my_aura(61295))
# Flame Shock 470411 on the nearest enemy without one while nobody is hurt or low: it runs while the shaman heals, each tick can make a Lava Burst
# instant, and it goes out on a walk, where no bolt does. On three enemies and more a standing shaman has Chain Lightning. An enemy
# near its death gives it no time to tick.
when knows(470411) and ready(470411) and in_combat and victim and group_members >= 2 and group_members < 10 and pull_gather != 1 and self_mana_pct >= 20 and (is_moving or target_enemies_within(10) < 3) and enemy_without_my_aura(188389, 40, 35) and count(party_members, alive and hp_pct <= 85) == 0 and count(party_members, alive and projected_hp_pct < 70) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 2500) -> cast 470411 enemy_without_my_aura(188389, 40, 35)
# With every member above 85 percent a Healing Wave is mostly overhealing and Riptide and the totems refill them: Lightning Bolt 188196 on one enemy,
# Chain Lightning 188443 on two, unless a member is projected low or about to lose a fifth of its health, or a party-wide hit lands within the cast after it.
when knows(188443) and ready(188443) and in_combat and victim and group_members >= 2 and group_members < 10 and pull_gather != 1 and not is_moving and self_mana_pct >= 40 and target_enemies_within(10) >= 2 and count(party_members, alive and hp_pct <= 85) == 0 and count(party_members, alive and projected_hp_pct < 70) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 4000) -> cast 188443 victim
when knows(188196) and ready(188196) and in_combat and victim and group_members >= 2 and group_members < 10 and pull_gather != 1 and not is_moving and self_mana_pct >= 40 and count(party_members, alive and hp_pct <= 85) == 0 and count(party_members, alive and projected_hp_pct < 70) == 0 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) == 0 and (party_hit_ms(25) < 0 or party_hit_ms(25) > 4000) -> cast 188196 victim
# Healing Wave (77472, cast through 8004) fills every global cooldown the rows above leave while a member is hurt: it costs little mana, and
# each one can call an Ancestral Awakening 382311 heal on the member hurt most (the guide's priority ends in Chain Heal or Healing Wave,
# never in waiting), between the encounters from 80 percent mana up, from half of it when the hurt member is about to lose more. The rows above answer the tank only from 70 percent health down.
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members >= 2 and group_members < 10 and pull_gather != 1 and not is_moving and self_mana_pct >= 40 and (encounter_in_progress or self_mana_pct >= 80 or (self_mana_pct >= 50 and any(party_members, alive and distance <= 40 and hp_pct <= 90 and projected_loss_pct(5000) >= 10))) and mana_budget_pct >= 100 and any(party_members, alive and distance <= 40 and hp_pct <= 90) -> cast 8004 lowest_hp(party_members, alive and distance <= 40 and hp_pct <= 90)
# Purge 370 takes a beneficial Magic effect off the enemy the party fights, on a global cooldown no heal needs.
when knows(370) and ready(370) and in_combat and victim and target_dispellable(1) and group_members < 10 and self_mana_pct >= 30 and target_distance <= 30 and count(party_members, hp_pct <= 70) == 0 and party_hit_ms(25) < 0 -> cast 370 victim
# No damage spell while a hit on the whole party is on its way or ticks (`party_hit_ms(25)`), in a party.
# Item 1125: no damage spell (steps 8-11) while a party member is below 70 percent; in a party (under 10 members) Chain
# Lightning and Lightning Bolt none while one is at 90 percent or less, Flame Shock and Lava Burst none while three are at 90
# percent or less or one at 80 (the Mythic+ reference casts Lava Burst 5.0 times a minute). In a raid (10+ members) Flame Shock
# and Lava Burst stay off: the raid finder reference player spends its spare global cooldowns on Lightning Bolt only.
# step 8: 188443 Chain Lightning on two or more enemies (target_enemies_within counts the target), Lightning Bolt on one
when knows(188443) and self_level >= 24 and ready(188443) and in_combat and not own_aura_up(188443) and not weapon_imbued(188443) and not poison_class_up(188443) and not heal_not_needed(188443) and not dot_still_running(188443) and count(party_members, hp_pct < 70) == 0 and (group_members >= 10 or count(party_members, hp_pct <= 90) == 0) and target_enemies_within(10) >= 2 and (group_members >= 10 or count(party_members, alive and role != tank and projected_loss_pct(4000) >= 15) == 0) and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 188443
# step 9: 470411 Flame Shock. The cast only triggers 188389, whose aura holds the periodic damage, so the refresh gate reads
# 188389 (on 470411 it never holds and Flame Shock was recast on every free global cooldown).
when knows(470411) and self_level >= 10 and ready(470411) and in_combat and not own_aura_up(470411) and not weapon_imbued(470411) and not poison_class_up(470411) and not heal_not_needed(470411) and not dot_still_running(188389) and count(party_members, hp_pct < 70) == 0 and (group_members >= 10 or (count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0)) and group_members < 10 and (group_members >= 10 or count(party_members, alive and role != tank and projected_loss_pct(4000) >= 15) == 0) and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 470411
# step 10: 51505 Lava Burst
when knows(51505) and self_level >= 11 and ready(51505) and in_combat and not own_aura_up(51505) and not weapon_imbued(51505) and not poison_class_up(51505) and not heal_not_needed(51505) and not dot_still_running(51505) and count(party_members, hp_pct < 70) == 0 and (group_members >= 10 or (count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0)) and group_members < 10 and (group_members >= 10 or count(party_members, alive and role != tank and projected_loss_pct(4000) >= 15) == 0) and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 51505
# step 11: 188196 Lightning Bolt
when knows(188196) and self_level >= 1 and ready(188196) and in_combat and not own_aura_up(188196) and not weapon_imbued(188196) and not poison_class_up(188196) and not heal_not_needed(188196) and not dot_still_running(188196) and count(party_members, hp_pct < 70) == 0 and (group_members >= 10 or count(party_members, hp_pct <= 90) == 0) and (group_members >= 10 or count(party_members, alive and role != tank and projected_loss_pct(4000) >= 15) == 0) and (group_members >= 10 or party_hit_ms(25) < 0) -> cast 188196
