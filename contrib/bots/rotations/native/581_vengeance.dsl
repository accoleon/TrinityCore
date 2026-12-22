strategy native
spec 581
comment tank template (_templates/tank.dsl): Midnight 12.1.5 guides + SimulationCraft midnight APL
hold_tank_swing 0
out_of_melee_rotation 1

# Hand-maintained: this file is the source (there is no importer). It follows `_templates/tank.dsl`'s
# section order. Fury (power 17) is not scaled; the Soul Fragment count is the stacks of aura 203981.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_demon_hunter.dsl

# Item 1033: Darkness when Bot.Timeline.GroupCooldownMembers members are projected deadly, one per window (party claim); healers have the first call.
include _kits/group_cd.dsl 196718
# 2. Taunts: own target, off target (Torment 185245 is the class taunt), Sigil of Chains 202138 on three
#    loose enemies.
include _kits/taunt_loose.dsl
include _kits/taunt_peel.dsl
when in_combat and role == tank and knows(202138) and loose_enemies(15) >= 3 and untaunted_enemy and ready(202138) -> cast_at 202138 at untaunted

# 3. Interrupt: Disrupt 183752; Chaos Nova 179057 (25 Fury) on a pack, not on the gather walk
#    (`pull_gather` 1): it would hold the pack back from the tank.
include _kits/kick_pvp.dsl 183752 10
when in_combat and pull_gather != 1 and knows(179057) and attackers >= 3 and power(17) >= 25 and ready(179057) -> cast 179057

# Item 1033: the wall on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold wall below.
when in_combat and knows(187827) and self_deadly and not has_aura(187827) and ready(187827) -> cast 187827
# 4. Defensives: Metamorphosis 187827 when hurt or on a big pack; Fiery Brand 204021 on a pack or when hurt;
#    on the gather walk only when hurt, the stand takes them.
when in_combat and knows(187827) and (self_hp_pct <= 50 or (attackers >= 4 and pull_gather != 1)) and ready(187827) -> cast 187827
when victim and knows(204021) and ((attackers >= 2 and pull_gather != 1) or self_hp_pct <= 70) and ready(204021) -> cast 204021 victim
# On a boss-sized victim (ten times the bot's health or more) in melee: Metamorphosis on cooldown, and Fiery Brand
# whenever its debuff 207771 is off the victim, as retail Vengeance tanks a raid boss.
when in_combat and victim and knows(187827) and victim_max_hp >= max_hp * 10 and enemies_within(8) >= 1 and not has_aura(187827) and ready(187827) -> cast 187827
when in_combat and victim and knows(204021) and victim_max_hp >= max_hp * 10 and not target_aura(207771) and ready(204021) -> cast 204021 victim

# 5. Active mitigation: Demon Spikes 203720 (buff 203819) up while hit, never at capped charges.
when in_combat and knows(203720) and attackers >= 1 and (not has_aura(203819) or charges(203720) >= 2) and ready(203720) -> cast 203720

# 5b. The gather walk (`pull_gather` 1): Throw Glaive 204157 on the creatures without the demon hunter's threat, Sigil of Flame 204596 where three or more
#     of them stand, both at 30 yd; Immolation Aura below burns those that follow. The channel and the pull back to the victim wait for the stand.
when in_combat and pull_gather == 1 and knows(204157) and enemy_cluster_count(8, 30, 1) >= 1 and ready(204157) -> cast 204157 enemy_cluster(8, 30, 1)
when in_combat and pull_gather == 1 and knows(204596) and enemy_cluster_count(8, 30, 1) >= 3 and ready(204596) -> cast_at 204596 at enemy_cluster(8, 30, 1)

# 6. Short cooldowns: Immolation Aura 258920, Sigil of Flame 204596 at the victim.
include _kits/aoe_combat.dsl 258920 8 1
when victim and pull_gather != 1 and knows(204596) and ready(204596) -> cast_at 204596 at victim

# 7. Ranged opener and gap closer: Throw Glaive 204157, Infernal Strike 189110.
when victim and knows(204157) and target_distance > 8 and ready(204157) -> cast 204157 victim
when victim and pull_gather != 1 and knows(189110) and target_distance > 10 and ready(189110) -> cast_at 189110 at victim

# 8. AoE threat: Spirit Bomb 247454 (40 Fury) at 4+ Soul Fragments; Fel Devastation 212084 (50 Fury).
when in_combat and knows(247454) and enemies_within(8) >= 1 and power(17) >= 40 and aura_stacks(203981) >= 4 and ready(247454) -> cast 247454
when in_combat and pull_gather != 1 and knows(212084) and enemies_within(8) >= 1 and power(17) >= 50 and ready(212084) -> cast 212084

# 11. Core builders: Fracture 263642 at 2 charges, then while fragments or Fury are short; Soul Carver
#     207407 inside Fiery Brand 207771; Sigil of Spite 390163. Fracture is Vengeance's override of Demon's
#     Bite 344859 (SpecializationSpells): a bot that does not answer knows(263642) casts 344859 and the
#     engine resolves the override (GetCastSpellInfo).
when victim and knows(263642) and charges(263642) >= 2 and ready(263642) -> cast 263642 victim
when victim and knows(207407) and target_aura(207771) and ready(207407) -> cast 207407 victim
when victim and pull_gather != 1 and knows(390163) and ready(390163) -> cast_at 390163 at victim
when victim and knows(263642) and (aura_stacks(203981) <= 4 or power(17) < 40) and ready(263642) -> cast 263642 victim
when victim and not knows(263642) and knows(344859) and (aura_stacks(203981) <= 4 or power(17) < 40) and ready(344859) -> cast 344859 victim

# 12. Spenders: Soul Cleave 228477 (35 Fury) at 3+ fragments, and above 60 Fury; Felblade 232893 below
#     80 Fury.
when victim and knows(228477) and power(17) >= 35 and aura_stacks(203981) >= 3 and ready(228477) -> cast 228477 victim
when victim and knows(228477) and power(17) >= 60 and ready(228477) -> cast 228477 victim
when victim and knows(232893) and power(17) <= 80 and ready(232893) -> cast 232893 victim

# 14. Filler: Fracture (or Demon's Bite resolving to it), Throw Glaive.
when victim and knows(263642) and ready(263642) -> cast 263642 victim
when victim and not knows(263642) and knows(344859) and ready(344859) -> cast 344859 victim
when victim and knows(204157) and ready(204157) -> cast 204157 victim

# 15. Swing.
when in_combat -> start_attack victim else current_target
