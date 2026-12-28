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
# On-use trinkets go with Ascendance 114050 (aura 1219480) on any pack and wait for it; the damage potion goes with
# Ascendance or the party's raid haste, whichever comes first (SimulationCraft's midnight Elemental list). Both are used just before the
# Ascendance cast below, so its Lava Bursts and the Meteor carry them; these two rows take what became ready during it.
when is_in_instance and in_combat and carries(damage_potion) > 0 and (has_aura(1219480) or (not knows(114050) and boss_fight) or has_aura(2825) or has_aura(32182) or has_aura(80353) or has_aura(390386) or has_aura(264667)) -> use_item damage_potion
when in_combat and victim and (has_aura(1219480) or not knows(114050)) -> use_trinket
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
# Capacitor Totem 192058 goes out on the controller's stop orders alone: the swings of a stunned pack land together on the tank at the stun's
# end, and the logged Elemental Shamans cast none or two in a key.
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
# The priority of the Wowhead Farseer guide with SimulationCraft's midnight Elemental list: the cooldowns, two and more targets
# (`target_enemies_within(10)`), one target.
# Maelstrom is power(11). Auras: Stormkeeper 191634, Master of the Elements 260734, Purging Flames 1259491, Lava Surge 77762, the class set's
# Flowing Elements 1300219 and its free spender 1300222. Flame Shock 470411 is Voltaic Blaze while the talent overrides it.
# Spiritwalker's Grace (79206) on a walk of more than 6 yd: Lightning Bolt, Lava Burst and the spenders are cast while moving for 15 s. While the
# tank draws a gather the threat holds the casts, so it is kept for the fight.
when knows(79206) and ready(79206) and in_combat and victim and is_moving and walk_remaining > 6 and pull_gather != 1 and not boss_near(79206) and not has_aura(79206) -> cast 79206 self
# The burst in the guide's order: Stormkeeper, Ancestral Swiftness, Voltaic Blaze, Ascendance. Ascendance goes out by itself while Stormkeeper is more
# than 15 s away. Each waits for a boss whose fight is about to begin (`boss_near`).
# All are kept while the tank still draws the pack (`pack_stacked`): Ascendance's Flame Shocks and Lava Bursts go to the enemies in reach at the
# cast, the Ancestors the first two call repeat the Chain Lightnings and Earthquakes of the next seconds, and the elemental Stormkeeper
# calls channels Stormfury on the pack. All stay out of the last creatures of a pack when the next gather stands before they
# would be back (`burst_waits`).
when knows(191634) and ready(191634) and in_combat and victim and not boss_near(191634) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(191634)) and not own_aura_up(191634) -> cast 191634
when knows(443454) and ready(443454) and in_combat and victim and not boss_near(443454) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(443454)) and not own_aura_up(443454) -> cast 443454
when knows(1259471) and knows(470411) and ready(470411) and victim and in_combat and target_enemies_within(10) >= 2 and not has_aura(260734) and knows(114050) and ready(114050) and not boss_near(114050) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(114050)) and not has_aura(1219480) and (has_aura(191634) or not knows(191634) or cd_remaining(191634) > 15000) -> cast 470411 victim
# The trinket and the potion are off the global cooldown: they are used while the one before Ascendance runs, once Ancestral Swiftness and Voltaic
# Blaze are out.
when knows(114050) and ready(114050) and in_combat and victim and not boss_near(114050) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(114050)) and not has_aura(1219480) and (has_aura(191634) or not knows(191634) or cd_remaining(191634) > 15000) and (not knows(443454) or not ready(443454)) and (target_enemies_within(10) < 2 or not knows(1259471) or not ready(470411) or has_aura(260734)) -> use_trinket
when is_in_instance and carries(damage_potion) > 0 and knows(114050) and ready(114050) and in_combat and victim and not boss_near(114050) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(114050)) and not has_aura(1219480) and (has_aura(191634) or not knows(191634) or cd_remaining(191634) > 15000) and (not knows(443454) or not ready(443454)) and (target_enemies_within(10) < 2 or not knows(1259471) or not ready(470411) or has_aura(260734)) -> use_item damage_potion
when knows(114050) and ready(114050) and in_combat and victim and not boss_near(114050) and pack_stacked(8, 60) and (encounter_in_progress or not burst_waits(114050)) and not has_aura(1219480) and (has_aura(191634) or not knows(191634) or cd_remaining(191634) > 15000) -> cast 114050
# With the class set (1296626) the end of Stormkeeper gives Flowing Elements and its free spender: its Chain Lightnings go out before the
# spenders while the Maelstrom they bring still fits.
when knows(188443) and ready(188443) and in_combat and has_aura(1296626) and has_aura(191634) and target_enemies_within(10) >= 3 and max_power(11) - power(11) >= 45 -> cast 188443
# Three and more targets; two keep the one-target priority below, with Purging Flames' Lava Burst and Voltaic Blaze from here.
# Earthquake (462620 at the target, 61882 at a place) from five, and from three with an Ancestor at the shaman's side
# (447244), who repeats it as a Chain Lightning and Elemental Blast as a Lava Burst. Elemental Blast at three and four without an
# Ancestor: with its critical strike, haste or mastery it is worth more there than Earthquake for the same Maelstrom. In an encounter, where
# the boss is worth more than the creatures round him, it goes up to four with one too.
# Earthquake is aimed at the enemy with the most others in its 8 yd, whichever the shaman's target is (an escorted caster, a creature on its
# way in); while the tank draws a gather, and in an encounter, it stays on the target.
when knows(462620) and ready(462620) and in_combat and affordable(462620) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 462620 enemy_cluster(8, 37)
when knows(462620) and ready(462620) and in_combat and affordable(462620) and (target_enemies_within(10) >= 5 or (target_enemies_within(10) >= 3 and (not knows(117014) or (has_aura(447244) and not encounter_in_progress)))) -> cast 462620
when knows(61882) and ready(61882) and in_combat and affordable(61882) and (target_enemies_within(10) >= 5 or (target_enemies_within(10) >= 3 and (not knows(117014) or (has_aura(447244) and not encounter_in_progress)))) -> cast 61882
when knows(117014) and ready(117014) and in_combat and affordable(117014) and target_enemies_within(10) >= 3 and ((target_enemies_within(10) < 5 and (encounter_in_progress or not has_aura(447244))) or (not knows(462620) and not knows(61882))) -> cast 117014
# Purging Flames' Lava Burst strikes every enemy with the shaman's Flame Shock: with Lava Surge, or before the next Voltaic Blaze renews the buff.
when knows(51505) and ready(51505) and in_combat and target_enemies_within(10) >= 2 and has_aura(1259491) and (has_aura(77762) or cd_remaining(470057) < 2000) -> cast 51505
# Voltaic Blaze on cooldown with Purging Flames 1259471, on a running-out Flame Shock without.
when knows(470411) and ready(470411) and victim and in_combat and target_enemies_within(10) >= 2 and not has_aura(260734) and (knows(1259471) or target_aura_remaining(188389) <= 5400) -> cast 470411 victim
when knows(188443) and ready(188443) and in_combat and target_enemies_within(10) >= 3 -> cast 188443
# A target that stands alone is no reason to leave the pack out: Voltaic Blaze, Purging Flames' Lava Burst and Chain Lightning go to the
# pack as Earthquake does.
when knows(1259471) and knows(470411) and ready(470411) and in_combat and not has_aura(260734) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 470411 enemy_cluster(8, 37)
when knows(51505) and ready(51505) and in_combat and has_aura(1259491) and (has_aura(77762) or cd_remaining(470057) < 2000) and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 51505 enemy_cluster(8, 37)
when knows(188443) and ready(188443) and in_combat and pull_gather != 1 and not encounter_in_progress and enemy_cluster_count(8, 37) >= 5 -> cast 188443 enemy_cluster(8, 37)
# One and two targets. The Maelstrom spenders go out free, near the Maelstrom cap or under Master of the Elements (the buff a Lava Burst leaves); otherwise
# Lava Burst opens the buff, and the filler spends it. At two targets the guide casts Elemental Blast whenever the Maelstrom is there.
when knows(117014) and ready(117014) and in_combat and affordable(117014) and (target_enemies_within(10) == 2 or has_aura(1300222) or max_power(11) - power(11) < 15 or has_aura(260734)) -> cast 117014
when knows(8042) and ready(8042) and in_combat and affordable(8042) and not knows(117014) and (has_aura(1300222) or max_power(11) - power(11) < 15 or has_aura(260734)) -> cast 8042
when knows(51505) and ready(51505) and in_combat and not has_aura(260734) -> cast 51505
when knows(470411) and ready(470411) and victim and in_combat and not has_aura(260734) and target_aura_remaining(188389) <= 5400 -> cast 470411 victim
# Voltaic Blaze outside Ascendance beats a Lightning Bolt.
when knows(470057) and knows(470411) and ready(470411) and victim and in_combat and not has_aura(1219480) and not has_aura(260734) -> cast 470411 victim
include _kits/buff_nolevel.dsl 462757
# Chain Lightning is the filler at two targets; Stormbringer (no Ancestral Swiftness 443454) keeps Lightning Bolt and Tempest there.
when knows(188443) and ready(188443) and in_combat and target_enemies_within(10) == 2 and knows(443454) -> cast 188443
when knows(188196) and ready(188196) and in_combat -> cast 188196
# On the move the cast-time spells above are skipped and the walk goes on to the instants below them: Lava Burst under
# Lava Surge (77762 makes it instant) is cast even with Master of the Elements up, then Flame Shock (470411, Voltaic Blaze
# while its override holds) and Frost Shock 196840 fill the move instead of an idle global cooldown. Lightning Bolt under Stormkeeper is
# instant and stays ahead of them.
when is_moving and knows(51505) and ready(51505) and in_combat and victim and has_aura(77762) -> cast 51505
when is_moving and knows(470411) and ready(470411) and in_combat and victim -> cast 470411 victim
when is_moving and knows(196840) and ready(196840) and in_combat and victim -> cast 196840 victim
