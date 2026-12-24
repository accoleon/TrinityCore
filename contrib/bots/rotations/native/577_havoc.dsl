strategy native
spec 577
comment Havoc priority (Metamorphosis > The Hunt > Reaver's Glaive > enhanced Chaos Strike > Essence Break window > Eye Beam > Essence Break > Blade Dance > Chaos Strike > Felblade > Immolation Aura)
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.
#
# The Havoc priority, first match wins: SimulationCraft's Aldrachi Reaver list over the leveling one. The core grants the spells by level
# (the framework only picks talents), so every rule is gated on `knows(id)` - a level-10 Demon
# Hunter plays only what a level-10 Demon Hunter knows. `self_level` appears only where the level
# changes the rule itself (Blade Dance's 2+ enemies condition before level 15). Fury spenders wait
# on their cost (`self_power`) so the core never refuses them NO_POWER, and every targeted spell
# names the victim so none is cast without one. Metamorphosis' replacements (Annihilation 201427,
# Death Sweep 210152) are engine overrides of Chaos Strike / Blade Dance: the rule names the base
# spell the bot knows and the engine casts the override while the form lasts.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_demon_hunter.dsl

# Item 1033: Darkness when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 196718
include _kits/taunt_peel.dsl
# Disrupt (183752): interrupt the victim's cast.
when knows(183752) and ready(183752) and victim and in_combat and interruptible_caster -> cast 183752 victim
# Item 1033: the wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
when knows(198589) and ready(198589) and in_combat and self_deadly and not has_aura(198589) -> cast 198589 self
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 198589 212800 60
# Blur (198589): the defensive at low health.
when knows(198589) and ready(198589) and in_combat and self_hp_pct <= 35 -> cast 198589 self
# 1. Metamorphosis (191427) resets Eye Beam and Blade Dance (Chaotic Transformation 388112): it waits until both are on
#    cooldown, Eye Beam for more than 8 s.
when knows(191427) and ready(191427) and victim and in_combat and target_distance <= 8 and cd_remaining(198013) > 8000 and cd_remaining(188499) > 0 -> cast_at 191427 at victim
# The Hunt (370965; DB2 also names 323639): it readies Reaver's Glaive (444686), so it waits until that one is thrown.
# The Hunt goes into the window of an Eye Beam already pressed: an Eye Beam kept for a larger pack keeps The Hunt with it.
when knows(370965) and ready(370965) and victim and in_combat and not has_aura(444686) and (not knows(198013) or cd_remaining(198013) > 0) -> cast 370965 victim
when knows(323639) and ready(323639) and victim and in_combat -> cast 323639 victim
# 2. Felblade (232893) to engage: the victim is out of melee range (Felblade reaches 15 yd).
when knows(232893) and ready(232893) and victim and in_combat and target_distance > 5 and target_distance <= 15 -> cast 232893 victim
# 3. Consuming Fire (452487) / Abyssal Gaze (452497, 30 fury) while in Metamorphosis (162264).
when knows(452487) and ready(452487) and victim and in_combat and has_aura(162264) and target_distance <= 8 -> cast 452487 victim
when knows(452497) and ready(452497) and victim and in_combat and has_aura(162264) and target_distance <= 15 and self_power >= 30 -> cast 452497 victim
# 4. Reaver's Glaive (442294, the override of Throw Glaive while 444686 is up) when both of its enhancements
#    (Rending Strike 442442, Glaive Flurry 442435) are spent. It uses no Throw Glaive charge, so `ready` does not gate it.
when knows(185123) and has_aura(444686) and victim and in_combat and target_distance <= 30 and not has_aura(442442) and not has_aura(442435) -> cast 185123 victim
# Chaos Strike with Rending Strike: after Blade Dance spent Glaive Flurry (two Reaver's Marks); on 2+ enemies before it, so
#    that Blade Dance is the second enhanced ability and Fury of the Aldrachi deals its larger set of slashes.
when knows(162794) and ready(162794) and victim and in_combat and target_distance <= 5 and self_power >= 40 and has_aura(442442) and not has_aura(442435) -> cast 162794 victim
when knows(162794) and ready(162794) and victim and in_combat and target_distance <= 5 and self_power >= 40 and has_aura(442442) and target_enemies_within(8) >= 2 -> cast 162794 victim
# Essence Break's window (320338 on the victim): Blade Dance and Chaos Strike each strike the debuffed enemies again.
when knows(188499) and ready(188499) and victim and in_combat and target_distance <= 8 and self_power >= 35 and target_aura_remaining(320338) > 0 -> cast 188499
when knows(162794) and ready(162794) and victim and in_combat and target_distance <= 5 and self_power >= 40 and target_aura_remaining(320338) > 0 -> cast 162794 victim
# 5. Eye Beam (198013, 30 fury) on cooldown: a 20 yd frontal beam.
when knows(198013) and ready(198013) and victim and in_combat and target_distance <= 15 and self_power >= 30 -> cast 198013 victim
# 6. Essence Break (258860): a frontal slash whose 4 s window wants the Fury for the strikes that follow; held while Eye
#    Beam's channel would fall into the window.
when knows(258860) and ready(258860) and victim and in_combat and target_distance <= 8 and self_power >= 40 and cd_remaining(198013) > 4000 -> cast 258860 victim
# 7. Blade Dance (188499, 35 fury; Death Sweep 210152 in Metamorphosis) on cooldown from level 15;
#    before level 15 only when the victim has 2+ enemies within 8 yd (itself included).
when knows(188499) and ready(188499) and victim and in_combat and target_distance <= 8 and self_power >= 35 and self_level >= 15 -> cast 188499
when knows(188499) and ready(188499) and victim and in_combat and target_distance <= 8 and self_power >= 35 and target_enemies_within(8) >= 2 -> cast 188499
# 8. Chaos Strike (162794, 40 fury; Annihilation 201427 in Metamorphosis) whenever fury allows; the
#    base Chaos Strike (344862) is the same rule before the Havoc override is granted (level 10).
when knows(162794) and ready(162794) and victim and in_combat and target_distance <= 5 and self_power >= 40 -> cast 162794 victim
when knows(344862) and not knows(162794) and ready(344862) and victim and in_combat and target_distance <= 5 and self_power >= 40 -> cast 344862 victim
# 9. Felblade (232893) to generate fury; Warblade's Hunger (442502) has it consume the nearby soul fragments.
when knows(232893) and ready(232893) and victim and in_combat and target_distance <= 15 -> cast 232893 victim
# 10. Immolation Aura (258920): an 8 yd aura around the bot that also builds fury.
when knows(258920) and ready(258920) and victim and in_combat and target_distance <= 8 -> cast 258920
# Demon's Bite (344859): the fury builder below Felblade - fury does not regenerate in combat, and
#    Felblade alone cannot keep the spenders fed. The rule casts the button spell 344859, which
#    triggers the Havoc damage spell 162243; a direct 162243 cast is accepted and deals no damage.
#    Once the bot has Demon Blades (203555, a Havoc specialization spell) the core refuses 162243
#    SPELL_FAILED_CASTER_AURASTATE (SpellAuraRestrictions ExcludeCasterAuraSpell=203555): Demon
#    Blades replaces the button with a melee-swing proc (203796, damage and fury), so the builders
#    are then auto-attacks, Felblade and Immolation Aura.
when knows(344859) and not has_aura(203555) and ready(344859) and victim and in_combat and target_distance <= 5 -> cast 344859 victim
# 11. Throw Glaive (185123, 25 fury) to pull from range: in melee Screaming Brutality (1220506) spends its charges.
when knows(185123) and ready(185123) and victim and in_combat and target_distance > 5 and target_distance <= 30 and self_power >= 25 -> cast 185123 victim
