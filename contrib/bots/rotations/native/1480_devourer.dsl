strategy native
spec 1480
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0
# Devourer casts from range (Consume, Reap, Void Ray and Collapsing Star reach 25 yd). Its soul fragments land beside the
# enemy and a Devourer collects one by walking into it, so a bot that fights in melee walks over them and its Reap, Cull
# and Eradicate gather none (Soulshaper adds each gathered soul's percent to the strike).
posture ranged
# In Void Metamorphosis 1217607 it fights in melee: Reaper's Toll's Hungering Slash strikes within 8 yards of the bot and
# Vengeful Retreat's strike hits around the spot it leaps from, and the reference Devourer lands both on nearly every cast.
melee_while_aura 1217607

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_demon_hunter.dsl

# step 0: 183752 Disrupt
include _kits/kick.dsl 183752 19
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 198589 212800 60
include _kits/defend_periodic.dsl 198589
# step 1: 198589 Blur
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
include _kits/defend_deadly.dsl 198589 18
include _kits/defend_hp.dsl 198589 18 35
# Void Metamorphosis entry (Void-Scarred): once the counter unlocks the form (Can Metamorphosis 1213809), Voidblade, then
# Vengeful Retreat and The Hunt while The Hunt is ready, then the form - the form resets Voidblade's cooldown, and The
# Hunt's strike lands as the form begins (SimulationCraft's voidscarred_hunt_entry; the reference Devourer opens each
# window this way). Vengeful Retreat is pressed only where the engine finds its landing free (`BotLeapLanding`), here and in the
# form; the entry goes on without it.
# Hungering Slash 1239525 takes the Voidblade button; at the entry it is not pressed, since the form turns the held
# Hungering Slash into Reaper's Toll (the reference never casts Hungering Slash between the entry Voidblade and the form).
# Inside an instance the entry is held for the next boss while its pull comes within the cooldown (`boss_reserve`): the form's Predator's Wake shares The Hunt's
# cooldown category 2427, so a form entered on the trash before the boss leaves The Hunt on cooldown at the pull, and the
# reference Devourer opens the boss with The Hunt and the form.
when knows(1245412) and ready(1245412) and in_combat and victim and has_aura(1213809) and not has_aura(1217607) and not has_aura(1239525) and (not boss_reserve(1245412)) -> cast 1245412 victim
when knows(198793) and knows(1246167) and ready(198793) and ready(1246167) and in_combat and victim and has_aura(1213809) and not has_aura(1217607) and (not boss_reserve(198793)) -> cast 198793
when knows(1246167) and ready(1246167) and in_combat and victim and has_aura(1213809) and not has_aura(1217607) and (not boss_reserve(1246167)) -> cast 1246167 victim
# Void Metamorphosis: Vengeful Retreat while Voidstep 1223157 (from Reaper's Toll) gives it a charge; it is off the global
# cooldown.
when knows(198793) and ready(198793) and in_combat and has_aura(1217607) and has_aura(1223157) -> cast 198793
# step 2: 1217605 Void Metamorphosis (inside an instance only in a boss fight, as the entry above)
when knows(1217605) and self_level >= 10 and ready(1217605) and in_combat and (not boss_reserve(1217605)) and not own_aura_up(1217605) and not weapon_imbued(1217605) and not poison_class_up(1217605) and not heal_not_needed(1217605) and not dot_still_running(1217605) -> cast 1217605
# Void Metamorphosis: Reaper's Toll while the window Pierce the Veil or Predator's Wake opens (1245523) lasts, then Pierce
# the Veil on every Voidblade charge. The Voidblade button resolves to whichever form override is up; Pierce the Veil's
# charge puts the bot beside its target, where Reaper's Toll's slash reaches.
# Reaper's Toll's slash strikes within 8 yards of the bot, so it waits for the charge that granted it to land.
when knows(1245412) and ready(1245412) and in_combat and victim and has_aura(1245523) and victim_distance <= 5 -> cast 1245412
when knows(1245412) and ready(1245412) and in_combat and victim and has_aura(1217607) and not has_aura(1245523) and (not has_aura(1239525) or victim_distance <= 5) -> cast 1245412
# Void Metamorphosis: Predator's Wake (The Hunt's override in the form) ahead of Void Ray, which is free in the form and
# otherwise takes every free global cooldown: each Collapsing Star resets Predator's Wake, and the reference Devourer casts
# it 1-4 s after every Collapsing Star.
when knows(1246167) and ready(1246167) and in_combat and victim and has_aura(1217607) -> cast 1246167
# step 3: 473728 Void Ray
include _kits/buff.dsl 473728 10
# step 4: 1226019 Reap
include _kits/buff.dsl 1226019 10
# step 5: 1246167 The Hunt - out of the form only as the form's entry (above)
# step 6: 1245412 Voidblade. Out of Void Metamorphosis it is kept for the form's entry (the row above), whose Hungering
# Slash 1239525 the form turns into Reaper's Toll: the reference Devourer casts Voidblade only 0.5-1.6 s before each form
# entry (14.1, 87.0, 159.6 s), and one cast earlier leaves it recharging and the slash expired at the entry.
when knows(1245412) and self_level >= 10 and ready(1245412) and in_combat and (has_aura(1217607) or not knows(1217605)) and ((not has_aura(1239525) and not has_aura(1245523)) or victim_distance <= 5) and not own_aura_up(1245412) and not weapon_imbued(1245412) and not poison_class_up(1245412) and not heal_not_needed(1245412) and not dot_still_running(1245412) -> cast 1245412
# step 7: 258920 Immolation Aura (Soul Immolation 1241937 for the Devourer). In Void Metamorphosis 1217607 it is cast only
# with every charge banked, so the charge Violent Transformation restores on entering the form is spent when the recharge
# would otherwise be lost: retail Devourers on Nek'zali never cast it at form entry (cast 7-23 s later with both charges
# back, or held until the form ends).
when knows(258920) and self_level >= 11 and ready(258920) and in_combat and (not has_aura(1217607) or charges(1241937) >= 2) and not own_aura_up(258920) and not weapon_imbued(258920) and not poison_class_up(258920) and not heal_not_needed(258920) and not dot_still_running(258920) -> cast 258920
# step 8: 473662 Consume
include _kits/buff.dsl 473662 10
