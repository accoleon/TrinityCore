strategy native
spec 577
comment Havoc priority (The Hunt > Metamorphosis > Reaver's Glaive > enhanced Chaos Strike > Essence Break window > Eye Beam > Essence Break > Blade Dance > Chaos Strike > Felblade > Immolation Aura; Immolation Aura before Felblade on several targets)
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.
#
# The Aldrachi Reaver lists of the Wowhead Havoc guide, one target and two or more, first match wins. The core grants the
# spells by level (the framework only picks talents), so every rule is gated on `knows(id)`. `self_level` appears only where
# the level changes the rule itself (Blade Dance's 2+ enemies condition before level 15). Fury spenders wait on their cost
# (`affordable`), and every targeted spell names the victim so none is cast without one. Metamorphosis' replacements
# (Annihilation 201427, Death Sweep 210152) are engine overrides of Chaos Strike and Blade Dance: the rule names the base
# spell the bot knows and the engine casts the override while the form 162264 lasts.
#
# Not pressed here:
# - Chaos Nova 179057 and Imprison 217832 stop casts and hold creatures on the controller's order, Consume Magic 278326
#   goes to a creature whose magic heals it on the purge's own reckoning.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_demon_hunter.dsl

# Darkness when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 196718
include _kits/taunt_peel.dsl
# Disrupt (183752): interrupt the victim's cast.
when knows(183752) and ready(183752) and victim and in_combat and interruptible_caster -> cast 183752 victim
# Blur (198589, its protection stands as aura 212800): on the bot's own deadly projection (any source; skipped when a claimed
# external lifts it above the floor), for a hit already aimed at the bot, and at low health.
when knows(198589) and ready(198589) and in_combat and self_deadly and not has_aura(212800) -> cast 198589 self
include _kits/defend_marked.dsl 198589 212800 60
when knows(198589) and ready(198589) and in_combat and self_hp_pct <= 35 and not has_aura(212800) and not defensive_held -> cast 198589 self

# The burst cooldowns wait until the drawn pack is stacked (`pack_stacked`), are kept for an encounter boss whose fight is
# about to begin (`boss_near`), and on one or two creatures wait for the rest of a pack still on its way. The long ones also
# wait for a larger fight that begins before they would be back (`burst_waits`); Eye Beam and Essence Break do so only on one
# or two creatures out of Metamorphosis. None of them goes into Essence Break's window (320338 on the victim), which is for
# Blade Dance and Chaos Strike. A cooldown the party's burst plan names is pressed by the plan.
# The Hunt (370965; DB2 also names 323639) readies Reaver's Glaive (444686), so it waits until that one is thrown.
when knows(370965) and ready(370965) and in_combat and victim and not has_aura(444686) and target_aura_remaining(320338) <= 0 and not boss_near(370965) and (encounter_in_progress or not burst_waits(370965)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast 370965 victim
when knows(323639) and ready(323639) and in_combat and victim and not boss_near(323639) and (encounter_in_progress or not burst_waits(323639)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast 323639 victim
# Metamorphosis (191427) resets Eye Beam and Blade Dance (Chaotic Transformation 388112): it waits until both are on cooldown,
# Eye Beam for more than 8 s.
when knows(191427) and ready(191427) and in_combat and victim and target_distance <= 8 and (not knows(198013) or cd_remaining(198013) > 8000) and cd_remaining(188499) > 0 and target_aura_remaining(320338) <= 0 and not boss_near(191427) and (encounter_in_progress or not burst_waits(191427)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast_at 191427 at victim
# Vengeful Retreat (198793, off the global cooldown) from melee just before Eye Beam: Initiative 388108 (critical strikes, 5 s),
# Exergy 206476 (damage, 20 s) and Tactical Retreat 389688 (Fury, 10 s) run through the burst. It goes 2 s ahead of Eye Beam, the
# time of the leap and of the way back, or when Eye Beam is further off than the retreat's own recharge (25 s, 20 s with
# Tactical Retreat), not into Essence Break's window, and only with a way back: Felblade, which Unhindered Assault 444931 readies,
# or Fel Rush. The engine judges the landing of both leaps and turns the bot for the retreat (`BotLeapLanding`).
when knows(198793) and ready(198793) and in_combat and victim and target_distance <= 5 and (has_aura(388108) or has_aura(389688) or has_aura(206476)) and (not knows(198013) or cd_remaining(198013) <= 2000 or cd_remaining(198013) > 20000) and ((knows(232893) and (has_aura(444931) or cd_remaining(232893) <= 1000)) or (knows(195072) and cd_remaining(195072) <= 1000)) and target_aura_remaining(320338) <= 0 and not boss_near(198013) and (encounter_in_progress or target_enemies_within(8) >= 3 or has_aura(162264) or not burst_waits(198013)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast 198793
# Felblade (232893) to engage and to come back from the retreat: the victim is out of melee range (Felblade reaches 15 yd).
when knows(232893) and ready(232893) and in_combat and victim and target_distance > 5 and target_distance <= 15 -> cast 232893 victim
# Fel Rush (195072) to the victim where Felblade does not reach it or is on cooldown: it runs 16.5 yd and strikes along 23 yd. It
# grants First In, Last Out's shield (1266497).
when knows(195072) and ready(195072) and in_combat and victim and target_distance > 11 and target_distance <= 21 and (not knows(232893) or not ready(232893) or target_distance > 15) -> cast 195072
# Consuming Fire (452487) and Abyssal Gaze (452497), the Fel-Scarred replacements in Metamorphosis.
when knows(452487) and ready(452487) and in_combat and victim and has_aura(162264) and target_distance <= 8 -> cast 452487 victim
when knows(452497) and ready(452497) and in_combat and victim and has_aura(162264) and target_distance <= 15 and affordable(452497) -> cast 452497 victim
# Reaver's Glaive (442294, the override of Throw Glaive while 444686 is up) when both of its enhancements (Rending Strike
# 442442, Glaive Flurry 442435) are spent. It uses no Throw Glaive charge, so `ready` does not gate it.
when knows(185123) and has_aura(444686) and in_combat and victim and target_distance <= 30 and not has_aura(442442) and not has_aura(442435) and target_aura_remaining(320338) <= 0 and pack_stacked(8, 70) -> cast 185123 victim
# Chaos Strike with Rending Strike: on two targets or more before Blade Dance, so that Blade Dance is the second enhanced
# ability and Fury of the Aldrachi deals 12 slashes instead of 3. On one target after it, which leaves two Reaver's Marks at once.
# The second mark goes on the victim that has the first while half of its health is left.
when knows(162794) and ready(162794) and in_combat and victim and target_distance <= 5 and affordable(162794) and has_aura(442442) and target_aura_stacks(442624) >= 1 and target_enemies_within(8) >= 2 and target_hp_pct >= 50 -> cast 162794 victim
# Chaos Strike leaves Reaver's Mark, onto which Wounded Quarry 442806 carries a share of the Physical damage dealt to the whole pack for as long as
# the marked enemy lives: with several enemies in reach it goes on the one with the most health left.
when knows(162794) and ready(162794) and in_combat and victim and affordable(162794) and has_aura(442442) and (not has_aura(442435) or target_enemies_within(8) >= 2) and any(nearby_enemies, distance <= 1 and hp > victim_hp) and healthiest_enemy(8) -> cast 162794 healthiest_enemy(8)
when knows(162794) and ready(162794) and in_combat and victim and target_distance <= 5 and affordable(162794) and has_aura(442442) and (not has_aura(442435) or target_enemies_within(8) >= 2) -> cast 162794 victim
# The victim is out of reach and another enemy of the pack is not: Rending Strike goes on that one.
when knows(162794) and ready(162794) and in_combat and victim and victim_distance > 5 and affordable(162794) and has_aura(442442) and (not has_aura(442435) or enemies_within(8) >= 2) and healthiest_enemy(5) -> cast 162794 healthiest_enemy(5)
# Essence Break's window: Blade Dance and Chaos Strike each strike the debuffed enemies again. Where Chaos Strike goes first,
# Blade Dance waits for it for the first 10 s of Rending Strike's 30 s.
when knows(188499) and ready(188499) and in_combat and victim and target_distance <= 8 and affordable(188499) and target_aura_remaining(320338) > 0 and (not has_aura(442442) or target_enemies_within(8) < 2 or self_aura_remaining(442442) <= 20000) -> cast 188499
when knows(162794) and ready(162794) and in_combat and victim and target_distance <= 5 and affordable(162794) and target_aura_remaining(320338) > 0 -> cast 162794 victim
# Eye Beam (198013): a 20 yd frontal beam.
when knows(198013) and ready(198013) and in_combat and victim and target_distance <= 15 and affordable(198013) and not boss_near(198013) and (encounter_in_progress or target_enemies_within(8) >= 3 or has_aura(162264) or not burst_waits(198013)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast 198013 victim
# Essence Break (258860): a frontal slash whose 4 s window wants the Fury for the strikes that follow; held while Eye Beam's
# channel would fall into the window.
when knows(258860) and ready(258860) and in_combat and victim and target_distance <= 8 and affordable(162794) and (not knows(198013) or cd_remaining(198013) > 4000) and not boss_near(258860) and (encounter_in_progress or target_enemies_within(8) >= 3 or has_aura(162264) or not burst_waits(258860)) and pack_stacked(8, 70) and (encounter_in_progress or target_enemies_within(8) >= 3 or enemies_within(8) * 3 >= enemies_within(40)) -> cast 258860 victim
# Blade Dance (188499) on cooldown from level 15, before that only when the victim has 2+ enemies within 8 yd (itself included).
when knows(188499) and ready(188499) and in_combat and victim and target_distance <= 8 and affordable(188499) and (self_level >= 15 or target_enemies_within(8) >= 2) and (not has_aura(442442) or target_enemies_within(8) < 2 or self_aura_remaining(442442) <= 20000) -> cast 188499
# Chaos Strike (162794) whenever fury allows; the base Chaos Strike (344862) is the same rule before the Havoc override is granted.
when knows(162794) and ready(162794) and in_combat and victim and target_distance <= 5 and affordable(162794) -> cast 162794 victim
when knows(344862) and not knows(162794) and ready(344862) and in_combat and victim and target_distance <= 5 and affordable(344862) -> cast 344862 victim
# Immolation Aura (258920), an 8 yd aura around the bot that builds fury: before Felblade on two or more targets, behind it on one.
when knows(258920) and ready(258920) and in_combat and victim and target_distance <= 8 and target_enemies_within(8) >= 2 -> cast 258920
# Felblade to generate fury; Warblade's Hunger (442502) has it consume the nearby soul fragments.
when knows(232893) and ready(232893) and in_combat and victim and target_distance <= 15 -> cast 232893 victim
when knows(258920) and ready(258920) and in_combat and victim and target_distance <= 8 -> cast 258920
# Demon's Bite (344859): the fury builder below Felblade. The rule casts the button spell 344859, which triggers the Havoc
# damage spell 162243; a direct 162243 cast is accepted and deals no damage. Once the bot has Demon Blades (203555) the core
# refuses 162243 SPELL_FAILED_CASTER_AURASTATE (SpellAuraRestrictions ExcludeCasterAuraSpell=203555): Demon Blades replaces
# the button with a melee-swing proc (203796, damage and fury).
when knows(344859) and not has_aura(203555) and ready(344859) and in_combat and victim and target_distance <= 5 -> cast 344859 victim
# Throw Glaive (185123) from range; with Screaming Brutality (1220506) Blade Dance throws the glaives and spends the charges.
when knows(185123) and not has_aura(1220506) and not has_aura(444686) and ready(185123) and in_combat and victim and target_distance > 5 and target_distance <= 30 and affordable(185123) -> cast 185123 victim
