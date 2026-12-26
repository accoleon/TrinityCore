strategy native
spec 263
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
include _shared/trinkets.dsl
include _shared/leaving_shaman.dsl

# 8004 Healing Surge: the self-heal at low health, standing still (it has a cast time); ahead of the damage rules.
# Only without a living healer in the party, one cast heals about a tenth of the shaman's health for a whole damage cast, and not while the shaman
# strikes a creature that burns the party until it is dead.
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and self_hp_pct <= 50 and not is_moving and count(party_members, alive and role == healer) == 0 and not burner_first(12) -> cast 8004 self
# step 0: 57994 Wind Shear
include _kits/kick.dsl 57994 12
# The controller's dispel order (BotDispelPlan) names Cleanse Spirit 51886 when the party's healer cannot take the application.
include _kits/dispel_assigned.dsl 51886
# Poison Cleansing Totem 383013: the same order names it with two or more members poisoned within 30 yd (`BotDispelPlan::GroupCures`).
include _kits/dispel_assigned.dsl 383013
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 108271 108271 60
include _kits/defend_periodic.dsl 108271
# step 1: 108271 Astral Shift
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 108271 42
include _kits/defend_hp.dsl 108271 42 35
# step 2: 470057 Voltaic Blaze on cooldown (Wowhead Totemic rule 1: it keeps Flame Shock applied; with the 12.1 2-piece also on cooldown)
when knows(470057) and self_level >= 10 and ready(470057) and victim and in_combat -> cast 470057 victim
# step 3: 470411 Flame Shock
when knows(470411) and self_level >= 10 and ready(470411) and victim and in_combat and not target_aura(188389) -> cast 470411 victim
# step 4: 462854 Skyfury
when knows(462854) and self_level >= 16 and ready(462854) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(462854)) and not weapon_imbued(462854) and not poison_class_up(462854) and not heal_not_needed(462854) and not dot_still_running(462854) -> cast 462854
# step 5: 192106 Lightning Shield
# In and out of combat: Instinctive Imbuements 1270350 makes the shield give 3% of the primary stat, so it is up before a pull.
when knows(192106) and self_level >= 9 and ready(192106) and not has_aura(192106) -> cast 192106 self
# step 6: 33757 Windfury Weapon
# The gate's id is the *enchant* spell (334302 = SPELL_SHAMAN_WINDFURY_ENCHANTMENT), not the spell
# cast here: the client data carries no relation from 33757 to it (33757's only effect is a bare
# DUMMY, and `spell_shaman.cpp` is what casts the enchant), so the rotation names it (roadmap item
# 269). `weapon_imbued` reads that spell's own SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY.
when knows(33757) and self_level >= 10 and ready(33757) and in_combat and not own_aura_up(33757) and not weapon_imbued(334302) and not poison_class_up(33757) and not heal_not_needed(33757) and not dot_still_running(33757) -> cast 33757
# step 7: 318038 Flametongue Weapon
# 334294 = SPELL_SHAMAN_FLAMETONGUE_WEAPON_ENCHANT, same reason as Windfury above.
when knows(318038) and self_level >= 10 and ready(318038) and in_combat and not own_aura_up(318038) and not weapon_imbued(334294) and not poison_class_up(318038) and not heal_not_needed(318038) and not dot_still_running(318038) -> cast 318038
# step 8: 444995 Surging Totem, not while its override aura 1221347 stands (the button then casts the recall 1221348, step 8b's rule), at the victim's location (the spell summons it at its target location; the totem's Tremor
# reaches enemies within 8 yd of the totem, so one left where the bot stood when the fight opened hits nothing)
when knows(444995) and self_level >= 10 and ready(444995) and victim and in_combat and not has_aura(1221347) and not own_aura_up(444995) and not weapon_imbued(444995) and not poison_class_up(444995) and not heal_not_needed(444995) and not dot_still_running(444995) -> cast 444995 victim
# step 8b: 1221348 Surging Totem recall: cast as 444995, which the engine resolves to its override 1221348 (6 s cooldown) while the totem is out; the rule fires when the victim is beyond the totem's
# Tremor radius (455622, 8 yd; the totem lands beside the caster, so 12 yd leaves room for it) and no hostile in-combat unit stands inside it (a target switch to an add elsewhere leaves the totem);
# and the bot stands in melee of the victim (1221348 summons the totem beside the caster, so a recall from range lands it as far from the victim);
# own_summon_distance and own_summon_enemies are -1 with no totem out, so the rule never summons one by itself
when knows(444995) and ready(444995) and victim and in_combat and victim_distance <= 5 and own_summon_distance(225409) > 12 and own_summon_enemies(225409, 8) == 0 -> cast 444995 victim
# Stormbringer (Tempest 454009): SimulationCraft midnight shaman_enhancement.simc, actions.single_sb and actions.aoe, for this tree alone; the
# Totemic list below never runs with it. Maelstrom Weapon 344179 goes into Tempest, Lightning Bolt and Chain Lightning; Doom Winds 466772
# and Ascendance 114051 (which takes Doom Winds' button) wait for the pack to stand (`burst_waits`, `pack_stacked`), as each Stormstrike,
# Windstrike and Crash Lightning in them discharges a spell at it (Thorim's Invocation).
# The Doom Winds button: Ascendance with the talent, else Doom Winds.
when knows(454009) and knows(384352) and ready(384352) and victim and in_combat and victim_distance <= 8 and not has_aura(114051) and not has_aura(466772) and not boss_reserve(384352) and not burst_waits(384352) and not burst_waits(114051) and (encounter_in_progress or (boss_fight and not keystone_running) or not is_in_instance or pack_stacked(8, 60)) -> cast 384352
# Sundering with Feral Spirit or Surging Elements, on the pack or the boss
when knows(454009) and knows(197214) and ready(197214) and victim and in_combat and not has_aura(1218125) and not has_aura(114051) and target_enemies_within(10) >= 2 and pack_stacked(8, 60) -> cast 197214 victim
# Primordial Storm at 9 Maelstrom Weapon, or 5 when its window ends
when knows(454009) and knows(197214) and ready(197214) and victim and in_combat and has_aura(1218125) and (aura_stacks(344179) >= 9 or (self_aura_remaining(1218125) < 4000 and aura_stacks(344179) >= 5)) -> cast 197214 victim
# Ascendance: Windstrike (the Stormstrike button) with any Maelstrom Weapon to discharge
when knows(454009) and knows(17364) and ready(17364) and victim and in_combat and has_aura(114051) and aura_stacks(344179) > 0 -> cast 17364 victim
# Lightning Bolt (Tempest while 454015 is up) at a creature that burns the party, on the way to it or where no melee place at it is free of harmful ground
when knows(454009) and knows(188196) and ready(188196) and in_combat and burning_enemy(40) and aura_stacks(344179) >= 5 -> cast 188196 burning_enemy(40)
# a full Maelstrom Weapon before it overflows: Tempest (the Lightning Bolt button while 454015 is up), then Chain Lightning with two or more enemies, else Lightning Bolt
when knows(454009) and knows(188196) and ready(188196) and victim and in_combat and has_aura(454015) and aura_stacks(344179) >= 9 -> cast 188196 victim
when knows(454009) and knows(188443) and ready(188443) and victim and in_combat and target_enemies_within(10) >= 2 and aura_stacks(344179) >= 9 -> cast 188443 victim
when knows(454009) and knows(188196) and ready(188196) and victim and in_combat and aura_stacks(344179) >= 9 -> cast 188196 victim
when knows(454009) and knows(187874) and ready(187874) and victim and victim_takes_area and in_combat -> cast 187874 victim
when knows(454009) and knows(17364) and ready(17364) and victim and in_combat and (has_aura(114051) or has_aura(466772)) -> cast 17364 victim
# An empowered Chain Lightning (Arc Discharge 470532) is instant and is cast twice
when knows(454009) and knows(188443) and ready(188443) and victim and in_combat and has_aura(470532) and aura_stacks(344179) >= 5 -> cast 188443 victim
when knows(454009) and knows(17364) and ready(17364) and victim and in_combat -> cast 17364 victim
when knows(454009) and knows(197214) and ready(197214) and victim and victim_takes_area and in_combat and not has_aura(1218125) -> cast 197214 victim
when knows(454009) and knows(188443) and ready(188443) and victim and in_combat and target_enemies_within(10) >= 2 and aura_stacks(344179) >= 5 -> cast 188443 victim
when knows(454009) and knows(188196) and ready(188196) and victim and in_combat and aura_stacks(344179) >= 5 -> cast 188196 victim
when knows(454009) and knows(60103) and ready(60103) and victim and in_combat -> cast 60103 victim

# Steps 9 on follow Wowhead's Totemic raid priority (12.1.7; sources and hover notes in docs/evidence/i1763-enh9/totemic-sources.md),
# which agrees with Icy Veins' Totemic list except the Sundering position, and wins over Method's Stormbringer text and
# SimulationCraft's `actions.single_totemic` / `actions.aoe`. Single target: Voltaic Blaze (step 2) - Surging Totem - Lava Lash on
# Hot Hand 215785 or Whirling Fire 453405 - Sundering - Doom Winds - Primordial Storm at 10 Maelstrom Weapon 344179 (5 when
# its 1218125 window ends) - Crash Lightning - Stormstrike in Doom Winds 466772 - Lightning Bolt at 10 (5+ when Elemental
# Tempo 1250364 brings Lava Lash back, or when the spend extends Hot Hand) - Lava Lash - Stormstrike - Lightning Bolt at 5+.
# Two or more enemies within 10 yd of the victim (Chain Lightning from the second target): Sundering and Doom Winds ahead of
# the Hot Hand Lava Lash, Chain Lightning in place of Lightning Bolt. Ascendance is off in this build. Opener steps that cannot
# run: the pre-cast Crash Lightning and the pre-pot Potion of Recklessness (no pre-pull hook); the rest run in the opener's order below.
# step 9: 197214 Sundering ahead of the Hot Hand Lava Lash with two or more enemies (AoE rule 3), outside the Primordial Storm window
when not knows(454009) and knows(188196) and knows(187880) and ready(188196) and in_combat and burning_enemy(40) and aura_stacks(344179) >= 5 -> cast 188196 burning_enemy(40)
when not knows(454009) and knows(197214) and self_level >= 10 and ready(197214) and victim and in_combat and target_enemies_within(10) >= 2 and not has_aura(1218125) -> cast 197214 victim
# step 10: 384352 Doom Winds ahead of Lava Lash with two or more enemies (AoE rule 4); Doom Winds (60 s) is held for the next
# boss while its pull comes within the cooldown (`boss_reserve`), here and at step 13
when not knows(454009) and knows(384352) and self_level >= 10 and ready(384352) and victim and in_combat and target_enemies_within(10) >= 2 and not own_aura_up(384352) and not boss_reserve(384352) -> cast 384352
# step 11: 60103 Lava Lash with Hot Hand or Whirling Fire
when not knows(454009) and knows(60103) and self_level >= 11 and ready(60103) and victim and in_combat and (has_aura(215785) or has_aura(453405)) -> cast 60103 victim
# step 12: 197214 Sundering on cooldown after the Hot Hand Lava Lash, outside the Primordial Storm window (inside it, Sundering resolves to Primordial Storm)
when not knows(454009) and knows(197214) and self_level >= 10 and ready(197214) and victim and victim_takes_area and in_combat and not has_aura(1218125) -> cast 197214 victim
# step 13: 384352 Doom Winds
when not knows(454009) and knows(384352) and self_level >= 10 and ready(384352) and in_combat and not own_aura_up(384352) and not boss_reserve(384352) -> cast 384352
# step 14: 1218090 Primordial Storm (cast through Sundering 197214) at 10 Maelstrom Weapon, or 5 when the window ends
when not knows(454009) and knows(197214) and ready(197214) and victim and in_combat and has_aura(1218125) and (aura_stacks(344179) >= 10 or (self_aura_remaining(1218125) < 3500 and aura_stacks(344179) >= 5)) -> cast 197214 victim
# step 15: 187874 Crash Lightning on cooldown (Storm Unleashed: overlapping applications)
when not knows(454009) and knows(187874) and self_level >= 10 and ready(187874) and victim and victim_takes_area and in_combat and (knows(1262713) or not has_aura(1252415) or has_aura(466772)) -> cast 187874 victim
# step 16: 17364 Stormstrike during Doom Winds (Thorim's Invocation discharges Lightning Bolt)
when not knows(454009) and knows(17364) and self_level >= 10 and ready(17364) and victim and in_combat and knows(384444) and has_aura(466772) -> cast 17364 victim
# step 17: 188443 Chain Lightning at 10 Maelstrom Weapon, or 5+ under the two Lightning Bolt conditions below, with two or more enemies near the victim
when not knows(454009) and knows(188443) and ready(188443) and victim and in_combat and target_enemies_within(10) >= 2 and (aura_stacks(344179) >= 10 or (aura_stacks(344179) >= 5 and ((knows(1250364) and cd_remaining(60103) > 1500 and cd_remaining(60103) <= aura_stacks(344179) * 300) or (has_aura(215785) and self_aura_remaining(215785) <= 3000)))) -> cast 188443 victim
# step 18: 188196 Lightning Bolt at 10 Maelstrom Weapon, or at 5+ when Elemental Tempo brings Lava Lash back before the spend ends or the spend extends Hot Hand for another cast
when not knows(454009) and knows(188196) and knows(187880) and ready(188196) and victim and in_combat and (aura_stacks(344179) >= 10 or (aura_stacks(344179) >= 5 and ((knows(1250364) and cd_remaining(60103) > 1500 and cd_remaining(60103) <= aura_stacks(344179) * 300) or (has_aura(215785) and self_aura_remaining(215785) <= 3000)))) -> cast 188196 victim
# step 19: 60103 Lava Lash
when not knows(454009) and knows(60103) and self_level >= 11 and ready(60103) and victim and in_combat -> cast 60103 victim
# step 20: 17364 Stormstrike
when not knows(454009) and knows(17364) and self_level >= 10 and ready(17364) and victim and in_combat -> cast 17364 victim
# step 21: 188443 Chain Lightning at 5 or more Maelstrom Weapon with two or more enemies near the victim
when not knows(454009) and knows(188443) and ready(188443) and victim and in_combat and aura_stacks(344179) >= 5 and target_enemies_within(10) >= 2 -> cast 188443 victim
# step 22: 188196 Lightning Bolt at 5 or more Maelstrom Weapon; below level 10 (no Maelstrom Weapon) the plain filler
when not knows(454009) and knows(188196) and ready(188196) and victim and in_combat and (aura_stacks(344179) >= 5 or not knows(187880)) -> cast 188196 victim
# step 23: 470411 Flame Shock
when knows(470411) and self_level >= 10 and ready(470411) and victim and in_combat -> cast 470411 victim
