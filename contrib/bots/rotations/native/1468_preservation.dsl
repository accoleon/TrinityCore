strategy native
spec 1468
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.
#
# Item 1136: the Midnight 12.1.5 dungeon priority (Method playstyle, Maxroll Mythic+) with the spells a level-22
# Preservation knows (Living Flame, Verdant Embrace, Echo, Reversion, Dream Breath, Disintegrate, Azure Strike, Rewind,
# Essence Burst 369299). Emerald Blossom 355913, Fire Breath 357208, Spiritbloom, Temporal Anomaly and Time Dilation keep
# their rows behind knows(). Reversion stays on the tank (pre-applied in combat, refreshed in its last 3 s) and spreads to
# hurt members; Echo goes on the tank ahead of the big heals; Essence Burst is spent first; Living Flame heals only below
# 70% and is otherwise the damage filler on the victim (never a cast with no target: a positive spell with no target goes
# to the bot itself); the non-emergency heals stop below 25% mana, the damage rows below 40%.

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
include _kits/lust.dsl 390386 80000000

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_evoker.dsl

# step 0: 351338 Quell
include _kits/kick.dsl 351338 10
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 363916 363916 60
include _kits/defend_periodic.dsl 363916
# step 1: 363916 Obsidian Scales
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 363916 60
include _kits/defend_hp.dsl 363916 60 35
# Item 1033: Time Dilation on the first member a specific timeline ability makes deadly and no claim covers.
# the instance controller's external order: the member it names, with the spell it names
include _kits/external_assigned.dsl 357170
include _kits/external_deadly.dsl 357170
when knows(357170) and ready(357170) and group_tank and group_tank_hp > 0 and target_projected_hp_pct <= 45 and not target_external_claimed -> cast 357170 group_tank
# Zephyr when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim).
include _kits/group_cd.dsl 374227
# Rewind heals each member for a share of the damage it took in the last 5 seconds, so it follows the damage and never leads to it. In a
# party (under 10 members): the damage of the last 5 seconds sums to 260 percent of a member's health; the logged evokers press
# it at 280 to 420 percent. In a raid: five or more members at 70 percent or less.
when knows(363534) and ready(363534) and in_combat and group_members < 10 and party_taken_pct(5000) >= 260 and not group_cooldown_claimed -> cast 363534
when knows(363534) and ready(363534) and in_combat and group_members >= 10 and count(party_members, hp_pct <= 70) >= 5 and not group_cooldown_claimed -> cast 363534
# In a party no stand puts three members under the deadly floor: Zephyr on the party's projected health loss within 6 s
# (`party_incoming_pct`, the health-scale projection), one per window.
# It is a damage reduction cooldown: 220 percent, Spirit Link Totem's threshold.
include _kits/group_cd_party.dsl 374227 220
# The instance controller's sequence plan: the raid cooldown its order names, issued shortly before the planned
# raid damage window (assigned_group_cooldown_spell); group_cooldown_claimed lets the order's holder through.
when assigned_group_cooldown_spell == 359816 and ready(359816) and not group_cooldown_claimed -> cast_at 359816 at lowest_friend
# A raid cooldown on the raid's damage taken: an encounter's raid damage event (raid_cooldown_window, the boss
# timeline's window after the event), or five or more members at 70 percent or less in a raid of ten or more
# (a boss's raid-wide damage over time, as raid healers press theirs once its stacks have built up), one per window (party claim).
when knows(359816) and ready(359816) and in_combat and group_members >= 10 and (raid_cooldown_window or count(party_members, hp_pct <= 70) >= 5) and not group_cooldown_claimed -> cast_at 359816 at lowest_friend
# The throughput cooldowns, unclaimed: Dream Flight on five or more members at 80 percent or less in a raid of ten or
# more; Tip the Scales 370553 (the next empowered spell instant at its top rank) with Dream Breath 355936 ready, on
# three or more members at 90 percent or less.
when knows(359816) and ready(359816) and in_combat and group_members >= 10 and count(party_members, hp_pct <= 80) >= 5 -> cast_at 359816 at lowest_friend
when knows(370553) and ready(370553) and in_combat and not has_aura(370553) and ready(355936) and count(party_members, hp_pct <= 90) >= 3 -> cast 370553 self
# The controller's dispel order (BotDispelPlan): the application and the dispeller are the board's; the rows below are the walk of a bot with no order.
include _kits/dispel_assigned.dsl 360823
# The healer's dispel (Naturalize) on a party member carrying a debuff it removes; an encounter's carried aura waits
# for its drop spot (BotEncounter::DispelHeld).
when knows(360823) and ready(360823) and in_combat and dispel_magic_poison -> cast 360823 dispel_magic_poison
# Oppressing Roar 372048 with Overawe 374346 (a 30 yd cone ahead of the evoker): it removes an enrage from each enemy in it. Only while no member is endangered.
when in_combat and knows(374346) and knows(372048) and ready(372048) and victim and target_dispellable(9) and target_distance <= 25 and not any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) -> cast 372048 victim
# Rewind: 3+ members at <= 30 percent.
when knows(363534) and ready(363534) and count(party_members, hp_pct <= 30) >= 3 -> cast 363534

# Emergency: Verdant Embrace on a member projected at or below 40 percent (any mana).
when knows(360995) and ready(360995) and target_projected_hp_pct <= 40 -> cast 360995 party_member
# Reversion on the tank: pre-applied in combat even at full health, refreshed in its last 3 s (any mana).
when knows(366155) and ready(366155) and in_combat and group_tank and target_aura_remaining(366155) <= 3000 -> cast 366155 group_tank

# Dream Breath at rank I (16 s HoT): 2+ members below 85 percent, or the tank below 70 percent; the payload turns the
# bot to face the injured members (spell_evo_dream_breath).
when knows(355936) and ready(355936) and in_combat and (self_mana_pct >= 25 or count(party_members, hp_pct <= 60) >= 2) and (count(party_members, hp_pct <= 85) >= 2 or (group_tank and group_tank_max_hp > 0 and (group_tank_hp * 100) / group_tank_max_hp <= 70)) -> cast 355936 empower 1
# Verdant Embrace on a single member projected below 60 percent.
when knows(360995) and ready(360995) and target_projected_hp_pct <= 60 -> cast 360995 party_member
# Reversion spread to hurt members without it.
when knows(366155) and ready(366155) and in_combat and self_mana_pct >= 25 -> cast 366155 first(party_members, hp_pct <= 90 and not has_aura(366155))
# Item 1033: pre-Reversion on the first member with enemy damage worth 15 percent of its health landing within Bot.Heal.LeadMs.
# In a party (under 10 members) the member's projected loss on the health scale (`projected_loss_pct`: casts, the melee on it and of the pack walking in, bleeds, its Stagger and absorbs), the cast-only `incoming_pct` in a raid.
when knows(366155) and ready(366155) and self_mana_pct >= 25 and group_members < 10 -> cast 366155 first(party_members, projected_loss_pct(lead_absorb) >= 15 and not has_aura(366155))
when knows(366155) and ready(366155) and self_mana_pct >= 25 and group_members >= 10 -> cast 366155 first(party_members, incoming_pct(lead_absorb) >= 15 and not has_aura(366155))
# Spiritbloom / Temporal Anomaly (not known at level 22).
when knows(367226) and ready(367226) and count(party_members, hp_pct <= 65) >= 2 -> cast 367226 lowest_friend
when knows(373861) and ready(373861) and self_mana_pct >= 25 and count(party_members, hp_pct <= 80) >= 2 -> cast 373861
# Essence Burst 369299 up (the next Echo / Emerald Blossom / Disintegrate is free): spend it first.
when knows(355913) and ready(355913) and has_aura(369299) and count(party_members, hp_pct <= 90) >= 2 -> cast 355913 lowest_friend
when knows(364343) and ready(364343) and has_aura(369299) and lowest_friend_hp_pct <= 90 -> cast 364343 lowest_friend
when knows(364343) and ready(364343) and has_aura(369299) and in_combat and group_tank and not target_aura(364343) -> cast 364343 group_tank
when knows(356995) and ready(356995) and has_aura(369299) and victim and in_combat and not any(party_members, hp_pct <= 90) -> cast 356995 victim

# Emerald Blossom with 3 Essence when 3+ members are hurt (ahead of Echo, so Echo does not starve it).
when knows(355913) and ready(355913) and power(19) >= 3 and self_mana_pct >= 25 and count(party_members, hp_pct <= 85) >= 3 -> cast 355913 lowest_friend
# Echo the tank (2 Essence) ahead of Verdant Embrace / Dream Breath while it is taking damage.
when knows(364343) and ready(364343) and power(19) >= 2 and in_combat and group_tank and target_hp_pct <= 90 and not target_aura(364343) and (not knows(355913) or count(party_members, hp_pct <= 85) < 3) -> cast 364343 group_tank
# Echo on the most hurt member below 75 percent (2 Essence), or at 4+ Essence (near the cap) on anyone below 95 percent.
when knows(364343) and ready(364343) and power(19) >= 2 and lowest_friend_hp_pct <= 75 -> cast 364343 lowest_friend
when knows(364343) and ready(364343) and power(19) >= 4 and in_combat and lowest_friend_hp_pct <= 95 -> cast 364343 lowest_friend
# Living Flame as a heal: a member projected below 45 percent at any mana, below 70 percent while mana holds.
when knows(361469) and ready(361469) and target_projected_hp_pct <= 45 -> cast 361469 party_member
when knows(361469) and ready(361469) and self_mana_pct >= 25 and target_projected_hp_pct <= 70 -> cast 361469 party_member

# step 4: 364342 Blessing of the Bronze
# Blessing of the Bronze: the cast 364342 is not an aura; the evoker's own buff is 381748, so the gate reads it
# (the 364342 aura gate never held and recast it on every cooldown).
when knows(364342) and self_level >= 30 and ready(364342) and in_combat and not has_aura(381748) -> cast 364342
# Damage, only while nobody is at or below 90 percent: Fire Breath (rank I) on cooldown, Disintegrate with 3+ Essence,
# Azure Strike while moving, Living Flame on the victim (Essence Burst fishing) while mana is at 40 percent or more.
when knows(357208) and ready(357208) and in_combat and victim and self_mana_pct >= 40 and not any(party_members, hp_pct <= 90) -> cast 357208 victim empower 1
when knows(356995) and ready(356995) and in_combat and victim and power(19) >= 3 and not any(party_members, hp_pct <= 90) -> cast 356995 victim
when knows(362969) and ready(362969) and in_combat and victim and is_moving and self_mana_pct >= 40 and not any(party_members, hp_pct <= 90) -> cast 362969 victim
when knows(361469) and ready(361469) and in_combat and victim and self_mana_pct >= 40 and not any(party_members, hp_pct <= 90) -> cast 361469 victim
