strategy native
spec 258
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

# The pre-pull opener (SimulationCraft midnight precombat `tentacle_slam`): in a boss pull's countdown it is started so
# its cast ends at the moment the countdown times the openers to (`prepull_opener`, just after the pull), on the boss
# (`prepull_target`).
when knows(1227280) and ready(1227280) and prepull_opener(1227280) -> cast 1227280 prepull_target

include _shared/recovery.dsl
include _shared/trinkets.dsl
include _shared/leaving_priest.dsl

# step 0: 15487 Silence
when knows(15487) and self_level >= 26 and ready(15487) and victim and in_combat and interruptible_caster -> cast 15487 victim
# Angelic Feather 121536 on the bot itself once a walk of 10 yd or more starts (hazard escape, soak, stand walk): its
# 40 percent speed (121557, 5 s) lands at once; a charge is spent whenever one is ready and no speed buff is up.
when knows(121536) and in_combat and charges(121536) >= 1 and is_moving and walk_remaining >= 10 and not has_aura(121557) and not has_aura(65081) -> cast 121536 self
# Fade 586 whenever damage is coming to the bot or landing on it (Translucent Image 373446: 10 percent less damage
# taken for 10 s; an add on it drops its threat).
when knows(586) and ready(586) and in_combat and (in_pending_impact or soaking or raid_cooldown_window or hazard_escaping or self_deadly or attackers >= 1 or damage_taken_pct >= 4) -> cast 586 self
# step 1: 19236 Desperate Prayer
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
when knows(19236) and self_level >= 10 and ready(19236) and in_combat and self_deadly and not has_aura(19236) -> cast 19236 self
when knows(19236) and self_level >= 10 and ready(19236) and in_combat and self_hp_pct <= 35 -> cast 19236 self
# step 2: 32379 Shadow Word: Death
when knows(32379) and self_level >= 14 and ready(32379) and victim and in_combat and target_hp_pct <= 20 -> cast 32379 victim
# step 3: 21562 Power Word: Fortitude
when knows(21562) and self_level >= 6 and ready(21562) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(21562)) and not weapon_imbued(21562) and not poison_class_up(21562) and not heal_not_needed(21562) and not dot_still_running(21562) -> cast 21562
# step 4: 232698 Shadowform
when knows(232698) and self_level >= 10 and ready(232698) and in_combat and not own_aura_up(232698) and not weapon_imbued(232698) and not poison_class_up(232698) and not heal_not_needed(232698) and not dot_still_running(232698) -> cast 232698
# Single-target priority: Wowhead's Archon list (Midnight), with SimulationCraft's priest_shadow.simc for the lines Wowhead
# leaves to cooldowns (Voidform, Void Volley). docs/evidence/i1716/shadow/source-priority.txt holds both lists.
# 1. Keep Vampiric Touch up: Tentacle Slam applies it, a hard cast when Tentacle Slam has no charge.
when knows(1227280) and ready(1227280) and victim and in_combat and target_aura_remaining(34914) == 0 -> cast 1227280 victim
when knows(34914) and ready(34914) and victim and in_combat and target_aura_remaining(34914) <= 4000 and not ready(1227280) -> cast 34914 victim
# 2. Halo. 3. Power Infusion.
when knows(120644) and ready(120644) and in_combat and victim -> cast 120644
# Inside an instance a major cooldown (a cooldown over 60 s) is held for the next boss while its pull comes within the cooldown (`boss_reserve`); outside an instance it is used as before.
when knows(10060) and self_level >= 58 and ready(10060) and in_combat and victim and not own_aura_up(10060) and (not boss_reserve(10060)) -> cast 10060
# Voidform once Vampiric Touch and Shadow Word: Pain are up (SimulationCraft cds: voidform,if=dots up); while a Void
# Volley charge is up (Voidform 1242171, Crushing Void 1279437) this button is Void Volley, spent at once.
when knows(228260) and ready(228260) and in_combat and victim and (has_aura(1242171) or has_aura(1279437) or ((not boss_reserve(228260)) and target_aura_remaining(34914) > 0 and target_aura_remaining(589) > 0)) -> cast 228260 victim
# 4. Shadow Word: Madness when it is not on the target or about to fall off, when Insanity is about to cap (raw power,
# 100 per point: 65 of 100), and during Voidform.
when knows(335467) and ready(335467) and affordable(335467) and in_combat and victim and (target_aura_remaining(335467) <= 3000 or power(13) >= 6500 or has_aura(194249)) -> cast 335467 victim
# 5. Mind Blast.
when knows(8092) and ready(8092) and in_combat and victim -> cast 8092 victim
# 6. Mind Flay: Insanity (Mind Flay's button while 391401 is up) when Shadow Word: Madness is on the target.
when knows(15407) and ready(15407) and in_combat and victim and has_aura(391401) and target_aura_remaining(335467) > 0 -> cast 15407 victim
# 8. Tentacle Slam on its charges (the class set 4pc turns each into a Void Volley).
when knows(1227280) and ready(1227280) and in_combat and victim -> cast 1227280 victim
# Shadow Word: Pain kept up for Shadow Weaving and Invoked Nightmare.
when knows(589) and ready(589) and in_combat and victim and target_aura_remaining(589) <= 4000 -> cast 589 victim
when knows(263165) and self_level >= 10 and ready(263165) and in_combat and victim -> cast 263165 victim
# 10. Mind Flay, the filler (Mind Flay: Insanity while its buff is up).
when knows(15407) and self_level >= 10 and ready(15407) and in_combat and victim -> cast 15407 victim
