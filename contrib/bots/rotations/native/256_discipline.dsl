strategy native
spec 256
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_priest.dsl

# Power Infusion 10060 (off the global cooldown) on the group's top recent damage dealer that carries no Power Infusion
# from any priest: retail Discipline casts it on cooldown in a raid fight.
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
when knows(10060) and ready(10060) and in_combat and group_members >= 2 and top_damage_ally(10060) and (not boss_reserve(10060)) -> cast 10060 top_damage_ally(10060)
# Movement and defensives. Angelic Feather 121536 on the bot itself once a walk of 10 yd or more starts (a hazard
# escape, a soak, a stand walk, a reach walk): cast at its own feet it grants 121557 (40 percent speed, 5 s) at once,
# so the bot is back at cast-time spells sooner; a charge is spent whenever one is ready and no speed buff is up.
when knows(121536) and in_combat and charges(121536) >= 1 and is_moving and walk_remaining >= 10 and not has_aura(121557) and not has_aura(65081) -> cast 121536 self
# Power Word: Shield on the bot itself on such a walk with no feather charge: Body and Soul 64129 speeds it (65081).
when knows(17) and knows(64129) and ready(17) and in_combat and is_moving and walk_remaining >= 10 and charges(121536) == 0 and not has_aura(121557) and not has_aura(65081) and not has_aura(17) -> cast 17 self
# Fade 586 whenever damage is coming to the bot or landing on it: with Translucent Image 373446 it takes 10 percent less
# damage for 10 s, and an add on it drops its threat. A pending impact on its spot, a soak it answers, the encounter's
# raid damage window, a hazard walk, a deadly projection, an enemy hitting it, or 4 percent of its health taken in 5 s.
when knows(586) and ready(586) and in_combat and (in_pending_impact or soaking or raid_cooldown_window or hazard_escaping or self_deadly or attackers >= 1 or damage_taken_pct >= 4) -> cast 586 self
# Leap of Faith 73325 on a member standing still in a pending impact that is due (it has not walked out).
when knows(73325) and charges(73325) >= 1 and in_combat and group_members >= 2 -> cast 73325 first(party_members, not is_self and impact_stuck and role != tank and distance >= 8 and distance <= 40)
# step 1: 19236 Desperate Prayer
# Before a soak the bot answers or the encounter's raid damage window, or at half health: 25 percent more maximum
# health for 10 s and the heal of that amount.
when knows(19236) and ready(19236) and in_combat and not has_aura(19236) and (soaking or raid_cooldown_window or self_hp_pct <= 50) -> cast 19236 self
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 19236 19236 60
include _kits/defend_periodic.dsl 19236
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 19236 10
include _kits/defend_hp.dsl 19236 10 35
# Item 1033: Pain Suppression on the first member a specific timeline ability (a boss ability, or a hit that alone crosses the floor) makes deadly and no claim covers; melee attrition never earns one. The low-HP row below stays as the emergency.
# the instance controller's external order: the member it names, with the spell it names
include _kits/external_assigned.dsl 33206
include _kits/external_deadly.dsl 33206
# Item 1033: Power Word: Barrier when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 62618
# In a party (under 10 members) no stand puts three members under the deadly floor: Power Word: Barrier when the party's projected
# health loss within 6 s sums to 220 percent of a member's health (`party_incoming_pct`, the health-scale projection), one per
# window: a damage reduction cooldown, at Restoration Shaman's Spirit Link Totem threshold.
include _kits/group_cd_party.dsl 62618 220
# The instance controller's sequence plan: the raid cooldown its order names, issued shortly before the planned
# raid damage window (assigned_group_cooldown_spell); group_cooldown_claimed lets the order's holder through.
include _kits/group_cd_assigned.dsl 62618
# A raid cooldown on the raid's damage taken: an encounter's raid damage event (raid_cooldown_window, the boss
# timeline's window after the event), or five or more members at 70 percent or less in a raid of ten or more
# (a boss's raid-wide damage over time, as raid healers press theirs once its stacks have built up), one per window (party claim).
include _kits/group_cd_raid.dsl 62618 70 5
# The healer's dispel (Purify) on a party member carrying a debuff it removes; an encounter's carried aura waits
# for its drop spot (BotEncounter::DispelHeld).
# Evangelism 472433: two Power Word: Radiance at 150 percent (spell_pri_evangelism), held for the ramp before planned
# raid damage: an encounter's raid damage window only.
when knows(472433) and ready(472433) and in_combat and group_members >= 5 and raid_cooldown_window -> cast 472433 lowest_ally
# The controller's dispel order (BotDispelPlan): the application and the dispeller are the board's; the rows below are the walk of a bot with no order.
include _kits/dispel_assigned.dsl 527
when knows(527) and ready(527) and in_combat and dispel_candidate(1) -> cast 527 dispel_candidate(1)
# step 1b: 33206 Pain Suppression
# Item 766: the emergency external on a falling projection - the member whose health 2.5 s ahead is at or below 30 percent.
when knows(33206) and ready(33206) and in_combat and target_projected_hp_pct <= 30 and not target_external_claimed -> cast 33206 party_member
# In a raid (more than five members) Void Shield (Power Word: Shield while Master the Darkness 1253591 is up) goes on the
# priest itself: it shields the priest and two allies, keeping the priest's own Atonement up and adding Atonement to two
# allies, as retail raid Discipline plays it.
when knows(17) and ready(17) and in_combat and group_members >= 6 and has_aura(1253591) -> cast 17 self
# step 1c: 17 Power Word: Shield before a predicted hit
# Item 1033: no `in_combat` guard - a healer whose tank alone is engaged is not itself in combat. Item 995: the first party member, shield not up, with enemy casts landing within Bot.Heal.LeadMs.Absorb worth 15 percent of its health - the tank about to take a Shadow Bolt, not only the lowest member.
# In a raid (more than five members) only as Void Shield (Master the Darkness 1253591 up): a raid member always has a
# hit landing, and retail raid Discipline casts the plain Power Word: Shield 0.4-2.4 times a minute.
# In a party (under 10 members) the member's projected loss on the health scale (`projected_loss_pct`: casts, the melee on it and of the pack walking in, bleeds, its Stagger and absorbs), the cast-only `incoming_pct` in a raid.
when knows(17) and self_level >= 10 and ready(17) and group_members <= 5 -> cast 17 first(party_members, projected_loss_pct(lead_absorb) >= 15 and not has_aura(17))
when knows(17) and self_level >= 10 and ready(17) and group_members > 5 and has_aura(1253591) -> cast 17 first(party_members, incoming_pct(lead_absorb) >= 15 and not has_aura(17))
# step 1d: 194509 Power Word: Radiance before a predicted AoE
# Item 995: 3+ party members each with 10 percent of their health landing within Bot.Heal.LeadMs.Heal.
# In a party (under 10 members) the member's projected loss on the health scale (`projected_loss_pct`: casts, the melee on it and of the pack walking in, bleeds, its Stagger and absorbs), the cast-only `incoming_pct` in a raid.
when knows(194509) and self_level >= 10 and ready(194509) and in_combat and group_members <= 5 and count(party_members, projected_loss_pct(lead_heal) >= 10) >= 3 -> cast 194509 first(party_members, projected_loss_pct(lead_heal) >= 10)
# Item 1128: Penance on the member projected below 60 percent - the ally Penance (47750) is the strongest and cheapest direct heal Discipline has while leveling, and applies Atonement.
# In a raid (more than five members) the ally Penance is the emergency heal only, at projected 35 percent: retail Discipline
# spends Penance on the enemy (Atonement heals through it) and heals with it a few times a fight.
when knows(47540) and ready(47540) and target_projected_hp_pct <= 59 and (group_members <= 5 or target_projected_hp_pct <= 35) -> cast 47540 party_member
# Item 1033: top off with Flash Heal the member projected below 60 percent (item 1128: was 50; below 40 percent mana only at projected 45).
# In a raid (more than five members) only on a Surge of Light (114255) proc: an instant, cheap Atonement applier; a plain
# Flash Heal costs more mana per second of Atonement than any other applier.
when knows(2061) and ready(2061) and target_projected_hp_pct <= 59 and (self_mana_pct >= 40 or target_projected_hp_pct <= 45) and (group_members <= 5 or has_aura(114255)) -> cast 2061 party_member
when knows(2061) and ready(2061) and in_combat and group_members >= 6 and has_aura(114255) -> cast 2061 first(party_members, not has_aura(194384) and hp_pct <= 95)
# Item 1128: Power Word: Shield keeps Atonement (194384) on the tank once it takes damage, so the damage spells below heal it.
# In a raid (more than five members) the plain shield goes on a tank at 85 percent or less (retail raid Discipline shields
# a tank every 30-50 s); Void Shield takes the tank row whenever Master the Darkness is up.
when knows(17) and ready(17) and has_aura(81749) and (group_members <= 5 or has_aura(1253591)) -> cast 17 first(party_members, role == tank and not has_aura(17) and not has_aura(194384) and (hp_pct <= 95 or incoming_pct(lead_absorb) >= 1))
when knows(17) and ready(17) and in_combat and group_members >= 6 -> cast 17 first(party_members, role == tank and not has_aura(17) and not has_aura(194384) and hp_pct <= 85)
# Atonement first - Power Word: Radiance on the first member without it, then Power Word: Shield on members with
# neither Atonement nor Weakened Soul (6788) - until a few members carry it; the damage rules below then heal through it.
# Power Word: Radiance spreads Atonement on its charges in a party; Evangelism adds its two casts in the raid damage
# window. Power Word: Shield spreads Atonement only in a party.
# In a raid Power Word: Radiance goes out on the priest once fewer than four members carry Atonement: the four injured
# allies take the Atonement.
when knows(194509) and ready(194509) and in_combat and has_aura(81749) and self_mana_pct >= 30 and group_members <= 5 and count(party_members, has_aura(194384)) < 6 -> cast 194509 first(party_members, not has_aura(194384))
when knows(194509) and ready(194509) and in_combat and has_aura(81749) and self_mana_pct >= 30 and group_members >= 6 and count(party_members, has_aura(194384)) < 4 -> cast 194509 self
# In a raid Void Shield (Power Word: Shield while Master the Darkness 1253591 is up) spreads Atonement: it shields three
# allies and applies Atonement to each, so it goes out as soon as Master the Darkness is up, on a member without Atonement.
when knows(17) and ready(17) and in_combat and has_aura(81749) and has_aura(1253591) and group_members >= 6 -> cast 17 first(party_members, not has_aura(194384))
# Once every member carries Atonement the upgrade is still spent at once (retail casts Void Shield whenever it is up):
# on the lowest member, so a second upgrade is never held behind it.
when knows(17) and ready(17) and in_combat and has_aura(1253591) and group_members >= 6 -> cast 17 lowest_ally
when knows(17) and ready(17) and in_combat and has_aura(81749) and self_mana_pct >= 25 and group_members <= 5 and count(party_members, has_aura(194384)) < 10 -> cast 17 first(party_members, not has_aura(194384) and not has_aura(6788))
# step 2: 17 Power Word: Shield
# Item 1128: below 40 percent mana only on a member at 60 percent (the tank's Atonement shield above stays); in a raid
# (more than five members) from 60 percent and only as Void Shield (Master the Darkness 1253591 up): a raid member is
# always at 60 percent, and retail raid Discipline casts the plain Power Word: Shield 0.4-2.4 times a minute.
when knows(17) and self_level >= 10 and ready(17) and not target_aura(17) and target_hp_pct <= 85 and (self_mana_pct >= 40 or target_hp_pct <= 60) and (group_members <= 5 or (target_hp_pct <= 60 and has_aura(1253591))) -> cast 17 party_member
# step 3b (item 207): Power Word: Radiance - the AoE heal, 3+ party members at <= 80%.
# (`knows(194509)` reads the bot's own spellbook: the framework grants no spells, so the rule
# fires only once the bot has learned Power Word: Radiance the way a player does.)
when knows(194509) and self_level >= 10 and ready(194509) and group_members <= 5 and count(party_members, hp_pct <= 80) >= 3 and target_hp_pct <= 80 -> cast 194509 party_member
# step 4: 2061 Flash Heal - item 1128: from 70 percent (was 60), the band below which the damage spells stop; below 40 percent mana from 50 percent.
# Not in a raid (more than five members): a member is always at 70 percent there; the projected row above is the raid's.
when knows(2061) and self_level >= 10 and ready(2061) and target_hp_pct <= 70 and (self_mana_pct >= 40 or target_hp_pct <= 50) and group_members <= 5 -> cast 2061 party_member
# step 5: 21562 Power Word: Fortitude
when knows(21562) and self_level >= 6 and ready(21562) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(21562)) and not weapon_imbued(21562) and not poison_class_up(21562) and not heal_not_needed(21562) and not dot_still_running(21562) -> cast 21562
# In a raid (more than five members) the damage rows ignore the count of members below 40 percent: the raid's heal rows
# answer those at projected 35 percent, and the rest heal through Atonement from these rows.
# Item 1128: no damage spell while a member is below 70 percent; with a hurt member, damage only while Atonement (194384) is on someone (or the bot has no Atonement talent 81749, or is ungrouped). Penance on the enemy before Mind Blast and Smite. Below 40 percent mana no Shadow Word: Pain or Mind Blast: Smite and Penance cost the least.
# In a raid Shadow Word: Pain and Mind Blast keep going down to 10 percent mana: they cost 1.8 and 1.5 percent, retail raid
# Discipline keeps Shadow Word: Pain up the whole fight, and their damage is the Atonement healing.
# step 6: 589 Shadow Word: Pain
when knows(589) and self_level >= 10 and ready(589) and in_combat and not own_aura_up(589) and not weapon_imbued(589) and not poison_class_up(589) and not heal_not_needed(589) and not dot_still_running(589) and (self_mana_pct >= 40 or (group_members >= 6 and self_mana_pct >= 10)) and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 589
# step 7: 47540 Penance
when knows(47540) and self_level >= 11 and ready(47540) and victim and in_combat and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 47540 victim
# step 8: 8092 Mind Blast
when knows(8092) and self_level >= 10 and ready(8092) and in_combat and not own_aura_up(8092) and not weapon_imbued(8092) and not poison_class_up(8092) and not heal_not_needed(8092) and not dot_still_running(8092) and (self_mana_pct >= 40 or (group_members >= 6 and self_mana_pct >= 10)) and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 8092
# step 9: 32379 Shadow Word: Death - ahead of Smite (Smite is the filler that is always castable, so a row below it
# never fires), on a victim at 20 percent health or less only: a victim it does not kill costs the priest 5 percent of
# its maximum health (32409, about what one cast deals above 20 percent), and below 20 percent it deals 150 percent more.
when knows(32379) and self_level >= 14 and ready(32379) and in_combat and victim and target_hp_pct <= 20 and not own_aura_up(32379) and not weapon_imbued(32379) and not poison_class_up(32379) and not heal_not_needed(32379) and not dot_still_running(32379) and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 32379
# step 10: 585 Smite
when knows(585) and self_level >= 1 and ready(585) and in_combat and not own_aura_up(585) and not weapon_imbued(585) and not poison_class_up(585) and not heal_not_needed(585) and not dot_still_running(585) and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 585
# While moving (the cast-time rows above wait): Power Word: Shield on an injured member without one (Body and Soul
# speeds it), Shadow Word: Pain on an enemy within 40 yd without the bot's, Holy Nova with an enemy and injured members
# within 12 yd. The rows below Smite are reached only while moving: standing, Smite is always castable.
when knows(17) and ready(17) and in_combat and is_moving and group_members >= 6 -> cast 17 first(party_members, not has_aura(17) and hp_pct <= 90 and distance <= 40)
when knows(589) and ready(589) and in_combat and is_moving and enemy_without_my_aura(589) and self_mana_pct >= 10 -> cast 589 enemy_without_my_aura(589)
when knows(132157) and ready(132157) and in_combat and is_moving and enemies_within(12) >= 1 and count(party_members, hp_pct <= 90 and distance <= 12) >= 2 -> cast 132157
# step 11: 132157 Holy Nova
when knows(132157) and self_level >= 31 and ready(132157) and in_combat and not own_aura_up(132157) and not weapon_imbued(132157) and not poison_class_up(132157) and not heal_not_needed(132157) and not dot_still_running(132157) and (group_members >= 6 or count(party_members, hp_pct < 40) <= 2) and (group_members <= 1 or not has_aura(81749) or count(party_members, has_aura(194384)) >= 1 or count(party_members, hp_pct <= 90) == 0) -> cast 132157
