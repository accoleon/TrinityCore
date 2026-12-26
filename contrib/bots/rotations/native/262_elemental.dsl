strategy native
spec 262
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `stormkeeper`, a buff on the shaman): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(191634) and ready(191634) and not is_moving and not has_aura(191634) and prepull_opener(191634) -> cast 191634

# The raid haste spell at a raid boss (at least 80 M maximum health; raid finder trash and adds stay under 50 M), while the
# bot carries no exhaustion aura: Sated 57724, Exhaustion 57723, Temporal Displacement 80354, Exhaustion 390435,
# Fatigued 264689, Insanity 95809. Only the group's raid haste caster casts it (`lust_caster`: the first of mage, shaman, evoker
# on the map, none while a member is exhausted), so one cast serves the raid. Out of a boss fight it is held while a boss
# of the instance is left (`boss_reserve`).
include _kits/lust.dsl 2825 80000000
include _kits/lust.dsl 32182 80000000

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_shaman.dsl
# Spirit Walk ends a root.
include _kits/break_root.dsl 58875

# 8004 Healing Surge: the self-heal at low health, standing still (it has a cast time); ahead of the damage rules.
# Only without a living healer in the party: one cast heals about a tenth of the shaman's health for a whole damage cast.
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and self_hp_pct <= 50 and not is_moving and count(party_members, alive and role == healer) == 0 and not burner_first(12) -> cast 8004 self
# step 0: 57994 Wind Shear
include _kits/kick.dsl 57994 12
# The controller's dispel order (BotDispelPlan) names Cleanse Spirit 51886 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 51886
# Poison Cleansing Totem 383013: the same order names it with two or more members poisoned within 30 yd (`BotDispelPlan::GroupCures`).
include _kits/dispel_assigned.dsl 383013
# An encounter's walking add (it walks to where it must not arrive): slowed, rooted or stunned before the damage.
when knows(196840) and ready(196840) and in_combat and victim and victim_walking_add and not victim_slowed and not target_aura(196840) -> cast 196840 victim
# A hit already aimed at the bot (a mark it carries): Ghost Wolf 2645, whose Spirit Wolf 260878 lowers the damage taken more the longer it is
# held, until it lands; Astral Shift for one that would kill through it.
when in_combat and group_members < 10 and has_aura(2645) and knows(260878) and marked_hit_pct(3000) >= 40 and not (marked_hit_pct(1500) >= self_hp_pct and ready(108271)) -> noop
when in_combat and group_members < 10 and knows(2645) and knows(260878) and ready(2645) and not has_aura(2645) and not has_aura(108271) and marked_hit_pct(3000) >= 40 -> cast 2645 self
when in_combat and group_members < 10 and knows(108271) and ready(108271) and not has_aura(108271) and marked_hit_pct(1500) >= self_hp_pct -> cast 108271 self
include _kits/defend_periodic.dsl 108271
# step 1: 108271 Astral Shift
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 108271 42
include _kits/defend_hp.dsl 108271 42 35
# Earth Elemental 198103 with Primordial Bond 1279819 (15 percent more maximum health for 30 s) while Astral Shift is not up. Without the
# talent the elemental taunts, which is the tank's part. The reference calls it at bosses only, never while a pack is gathered or fought.
when knows(198103) and knows(1279819) and ready(198103) and in_combat and encounter_in_progress and group_members < 10 and not has_aura(108271) and not has_aura(381755) and (self_deadly or self_hp_pct <= 40) and not defensive_held -> cast 198103 self
# Thunderstorm 51490 throws a creature that strikes the hurt shaman out of its reach. The +24 reference (nMqTCFLx9XH31vG6#14) casts two in 30
# minutes, each on two creatures of a pack; a gathering tank's pack stays where it is.
when knows(51490) and ready(51490) and in_combat and group_members < 10 and not boss_fight and pull_gather != 1 and melee_attackers_within(8) >= 1 and (self_deadly or self_hp_pct <= 50) -> cast 51490
# Capacitor Totem 192058 on a large pack that stands together (the reference casts one, at its first stand, and stuns eleven); while the
# party's interrupts are short it is kept for the controller's stop orders.
when knows(192058) and ready(192058) and victim and in_combat and pull_gather != 1 and target_enemies_within(8) >= 8 and pack_stacked(8, 60) and not interrupts_short and not is_moving -> cast 192058 victim
# step 2: 462854 Skyfury
when knows(462854) and self_level >= 16 and ready(462854) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(462854)) and not weapon_imbued(462854) and not poison_class_up(462854) and not heal_not_needed(462854) and not dot_still_running(462854) -> cast 462854
# step 3: 192106 Lightning Shield
# In and out of combat: Instinctive Imbuements 1270350 makes the shield give 3% of the primary stat, so it is up before a pull.
when knows(192106) and self_level >= 9 and ready(192106) and not has_aura(192106) -> cast 192106 self
# step 4: 318038 Flametongue Weapon
# The gate's id is the *enchant* spell (334294 = SPELL_SHAMAN_FLAMETONGUE_WEAPON_ENCHANT), not the
# spell cast here: the client data carries no relation from 318038 to it (318038's only effect is a
# bare DUMMY, and `spell_shaman.cpp` is what casts the enchant), so the rotation names it
# (roadmap item 269). `weapon_imbued` reads that spell's own SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY.
when knows(318038) and self_level >= 10 and ready(318038) and in_combat and not own_aura_up(318038) and not weapon_imbued(334294) and not poison_class_up(318038) and not heal_not_needed(318038) and not dot_still_running(318038) -> cast 318038
# step 5: 462757 Thunderstrike Ward
include _kits/buff.dsl 462757 10
# The priority after SimulationCraft's midnight Elemental list: up to two targets, then three and more (`target_enemies_within(10)`).
# Maelstrom is power(11). Auras: Stormkeeper 191634, Master of the Elements 260734, Purging Flames 1259491, Lava Surge 77762, an
# Ancestor at the shaman's side 447244, the class set's Flowing Elements 1300219 and its free spender 1300222. Flame Shock 470411 is
# Voltaic Blaze while the talent overrides it.
# Spiritwalker's Grace (79206) on the move: Lightning Bolt, Lava Burst and the spenders are cast while moving for 15 s.
when knows(79206) and ready(79206) and in_combat and victim and is_moving and not has_aura(79206) -> cast 79206 self
when knows(191634) and ready(191634) and in_combat and not own_aura_up(191634) and (not knows(114050) or has_aura(1219480) or (cd_remaining(114050) == 0 and not burst_waits(114050)) or (cd_remaining(114050) > 10000 and not burst_waits(191634))) -> cast 191634
when knows(443454) and ready(443454) and in_combat and not own_aura_up(443454) and (not knows(114050) or has_aura(1219480) or (cd_remaining(114050) == 0 and not burst_waits(114050)) or (cd_remaining(114050) > 10000 and not burst_waits(443454))) -> cast 443454
# Ascendance with Stormkeeper up (the logged shaman casts it half a second after Stormkeeper) and ahead of the Chain Lightning that would
# spend it; Stormkeeper and Ancestral Swiftness, whose Ancestors repeat the casts, wait for an Ascendance that is under 10 s away or kept for
# the stand (`burst_waits`). A shaman ordered to a creature off the pack casts it for the pack it reaches (`enemy_cluster_count`).
# Ascendance 114050 at a boss, and at a pack that stands together; held for a far larger stand seconds away (`burst_waits`).
# The +24 reference (nMqTCFLx9XH31vG6#14) casts 13 in 30 minutes, at its stands and its bosses.
# In a keystone `boss_fight` holds for every creature (ten times the shaman's health), so the encounter is asked for there and a pack is
# five or more: the reference has none on fewer than six.
when knows(114050) and ready(114050) and in_combat and victim and not has_aura(1219480) and (has_aura(191634) or not knows(191634) or cd_remaining(191634) > 10000) and not burst_waits(114050) and (encounter_in_progress or (boss_fight and not keystone_running) or ((target_enemies_within(10) >= 5 or (target_enemies_within(10) >= 3 and not keystone_running)) and pack_stacked(8, 60)) or (pull_gather != 1 and enemy_cluster_count(8, 37) >= 5)) -> cast 114050
# Three and more targets. Voltaic Blaze on cooldown with Purging Flames 1259471, on a running-out Flame Shock without.
when knows(470411) and ready(470411) and victim and in_combat and target_enemies_within(10) >= 3 and not has_aura(260734) and (knows(1259471) or target_aura_remaining(188389) <= 5400) -> cast 470411 victim
# Stormkeeper's Chain Lightning while its Maelstrom fits under the cap.
when knows(188443) and ready(188443) and in_combat and target_enemies_within(10) >= 3 and has_aura(191634) and max_power(11) - power(11) > 45 -> cast 188443
# The spenders: Earthquake (462620 at the target, 61882 at a place) from five targets, Elemental Blast at three and four: it also
# leaves one of its haste, mastery or critical strike buffs on the shaman.
# It is aimed at the enemy with the most others in its 8 yd, whichever the shaman's target is (an escorted caster, a creature on its
# way in); while the tank draws a gather, and in an encounter, it stays on the target.
when knows(462620) and ready(462620) and in_combat and affordable(462620) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 462620 enemy_cluster(8, 37)
when knows(462620) and ready(462620) and in_combat and affordable(462620) and target_enemies_within(10) >= 3 and (target_enemies_within(10) >= 5 or not knows(117014)) -> cast 462620
when knows(61882) and ready(61882) and in_combat and affordable(61882) and target_enemies_within(10) >= 3 and (target_enemies_within(10) >= 5 or not knows(117014)) -> cast 61882
when knows(117014) and ready(117014) and in_combat and affordable(117014) and target_enemies_within(10) >= 3 and target_enemies_within(10) <= 4 -> cast 117014
# Purging Flames' Lava Burst strikes every enemy with the shaman's Flame Shock.
when knows(51505) and ready(51505) and in_combat and target_enemies_within(10) >= 3 and has_aura(1259491) and (has_aura(77762) or cd_remaining(470057) < 2000) -> cast 51505
when knows(188443) and ready(188443) and in_combat and target_enemies_within(10) >= 3 -> cast 188443
# A target that stands alone is no reason to leave the pack out: Voltaic Blaze, Purging Flames' Lava Burst and Chain Lightning go to the
# pack as Earthquake does.
when knows(1259471) and knows(470411) and ready(470411) and in_combat and not has_aura(260734) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 470411 enemy_cluster(8, 37)
when knows(51505) and ready(51505) and in_combat and has_aura(1259491) and (has_aura(77762) or cd_remaining(470057) < 2000) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 51505 enemy_cluster(8, 37)
when knows(188443) and ready(188443) and in_combat and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 188443 enemy_cluster(8, 37)
# One and two targets.
when knows(470411) and ready(470411) and victim and in_combat and not has_aura(260734) and (target_aura_remaining(188389) <= 5400 or (knows(1259471) and target_enemies_within(10) >= 2)) -> cast 470411 victim
# The Maelstrom spenders go out free, under Master of the Elements (the buff a Lava Burst leaves) or near the Maelstrom cap; otherwise
# Lava Burst comes first and opens the buff.
when knows(117014) and ready(117014) and in_combat and affordable(117014) and (has_aura(260734) or max_power(11) - power(11) < 15 or (has_aura(1300219) and has_aura(1300222))) -> cast 117014
when knows(8042) and ready(8042) and in_combat and affordable(8042) and not knows(117014) and (has_aura(260734) or max_power(11) - power(11) < 15 or (has_aura(1300219) and has_aura(1300222))) -> cast 8042
when knows(51505) and ready(51505) and in_combat and not has_aura(260734) -> cast 51505
# Voltaic Blaze outside Ascendance beats a Lightning Bolt.
when knows(470057) and knows(470411) and ready(470411) and victim and in_combat and not has_aura(1219480) and not has_aura(260734) -> cast 470411 victim
# Chain Lightning at exactly two targets is the Farseer filler (Ancestral Swiftness 443454, the hero keystone) ahead of Lightning Bolt;
# Stormbringer keeps Lightning Bolt/Tempest there.
when knows(188443) and ready(188443) and in_combat and knows(443454) and target_enemies_within(10) >= 2 -> cast 188443
include _kits/buff_nolevel.dsl 462757
when knows(188196) and ready(188196) and in_combat -> cast 188196
# On the move the cast-time spells above are skipped and the walk goes on to the instants below them: Lava Burst under
# Lava Surge (77762 makes it instant) is cast even with Master of the Elements up, then Flame Shock (470411, Voltaic Blaze
# while its override holds) fills the move instead of an idle global cooldown. Lightning Bolt under Stormkeeper is instant
# and stays ahead of both.
when is_moving and knows(51505) and ready(51505) and in_combat and victim and has_aura(77762) -> cast 51505
when is_moving and knows(470411) and ready(470411) and in_combat and victim -> cast 470411 victim
