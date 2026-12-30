"""The rotation DSL's *declared* gate vocabulary (roadmap items 264/268).

One home for the gate table both importers emit against and `dslcheck.py` validates:
`GATES[name] = (kind, arity)`. It is declared vocabulary, not the authority - the engine's own
`GATES[]` in `BotRotationMgrDslParser.cpp` is, and `dslcheck.py --check-engine` re-reads it and reports
every name the two sides disagree about, so this table cannot drift silently.

`tools/voidspark-compiler/compile_voidspark.py` depends on this module for the Voidspark APL family;
the native SBA rows were imported once by a tool that no longer exists. This module depends on nothing but the standard
library, and in particular never on an importer.
"""

from __future__ import annotations

# --------------------------------------------------------------------------------------------
# The gate vocabulary the importers are *expected* to need. A gate an importer emits that is not
# listed here is still emitted by the Voidspark mapper - it is reported as engine surface to add
# (roadmap item 264: "add whatever the family demands") - so this table is documentation plus the
# one place the C++ evaluator is specified from.
# --------------------------------------------------------------------------------------------
GATES: dict[str, tuple[str, int]] = {
    # self / combat
    "in_combat": ("bool", 0),
    "is_alive": ("bool", 0),
    "self_hp_pct": ("int", 0),
    # Item 666: the bot's mana as a percent of its maximum, so a drink or mana-potion rule reads the
    # same scale as `self_hp_pct`; 100 for a bot without a mana pool, so those rules never fire.
    "self_mana_pct": ("int", 0),
    # The bot's mana now plus its projected gain (measured this fight, Mana Tide Totem when known) as a percent of its
    # projected spend at its measured rate over the fight's projected time left (the boss's projected kill in a boss fight,
    # the gather capacity lane's projected kill of the open pull in trash); 999 without a mana pool, out of combat or
    # in the fight's first 6 s.
    "mana_budget_pct": ("int", 0),
    # Item 666: true while the aura of the bot's last `use_item food` / `use_item drink` is on it, so
    # a target block holds the rest past its opening line until the food or drink has done its work.
    "eating": ("bool", 0),
    "drinking": ("bool", 0),
    # Item 668: how many usable items of a `use_item` category the bot carries (its argument is the
    # category name, not a number), so a conjure rule fires only when the bags hold none.
    "carries": ("int", 1),
    "is_moving": ("bool", 0),
    # True while the bot's in-instance hazard escape is under way (BotAI::IsHazardEscaping): the
    # engine starts only instants then, so a rule can pick the instant worth casting on the move.
    "hazard_escaping": ("bool", 0),
    # yards from the bot to the end of the move it is walking (0 standing still)
    "walk_remaining": ("int", 0),
    # the bot answers an encounter soak
    "soaking": ("bool", 0),
    # the bot stands in a pending boss impact
    "in_pending_impact": ("bool", 0),
    # damage the bot took over the last 5 s, percent of its maximum health
    "damage_taken_pct": ("int", 0),
    # Item 471: true while BotQuestMgr's rest gate holds the bot before its next pull (a target
    # block's `rest <pct>`, item 810). Lets a recovery rule tell "mounted, holding before a fight"
    # (recover) from "mounted, travelling" (natural regen is enough).
    "resting": ("bool", 0),
    # Item 669: the spec's `ready` condition (header directive, default `_shared/ready.dsl`) holds -
    # the bot is fit to pull again. A target block's `rest ready` holds until it is true.
    "ready_for_combat": ("bool", 0),
    # Item 869: true while the bot's LFG run is held at its first gather (no pull opened yet) and the
    # bot has not yet placed its party object (Refreshment Table / Soulwell) for the run.
    "first_gather": ("bool", 0),
    # 1 while the bot pulls a chained gather (drawing, bringing the pack back), 2 while it stands for the pack to close on
    # it, 0 otherwise (BotPullChainOrders::PullGatherPhase).
    "pull_gather": ("int", 0),
    # Milliseconds since the stand of the run's chained gather with a guide stand began, while that chain gathers or fights
    # (at least 1), 0 otherwise (BotPullChainOrders::PullStandMs).
    "stand_ms": ("int", 0),
    # Milliseconds until the tank that brings a drawn gather back is at its stand, -1 otherwise (BotPullApproachOrders::StandInMs).
    "stand_in_ms": ("int", 0),
    "gather_in_ms": ("int", 0),
    # The run's chained gather's pack stands stacked: (yards, percent) of the creatures fighting the party round its puller or the bot's own target;
    # false while the gather is drawn, true outside one and once the stand ended (BotPullApproachOrders::PackStacked).
    "pack_stacked": ("bool", 2),
    # The pack the party's tank fights (five creatures or more within Args[0] yd of it) stands away from the bot: fewer than half as many
    # stand within Args[0] yd of its target or, for a melee bot, of itself (BotPullApproachOrders::OffPack).
    "off_pack": ("bool", 1),
    # The enemies of the bot's party cast about as fast as its interrupts come back: stuns are kept for the controller's stop
    # orders (BotRotationMgr::InterruptsShort).
    "interrupts_short": ("bool", 0),
    "has_pet": ("bool", 0),
    # Item 344: the body reads `Args[0]` as a core `DispelType` and narrows the scan to it
    # (`HasDebuffOfType(bot, type)`) - the family filters its own *harmful* auras by type, so a bare
    # call could only answer "any debuff at all", which is what made the typed dispel rotation pick
    # its highest-priority dispel spell for a debuff it cannot remove.
    "self_dispellable": ("bool", 1),
    "map_id": ("int", 0),
    "aoe_preference": ("int", 0),
    "role": ("int", 0),
    "can_cast_while_moving": ("bool", 0),
    "last_cast_spell_id": ("int", 0),
    "self_guid": ("int", 0),
    "self_pos_x": ("int", 0),
    "self_pos_y": ("int", 0),
    "self_pos_z": ("int", 0),
    "power": ("int", 1),
    "power_pct": ("int", 1),
    "max_power": ("int", 1),
    "knows": ("bool", 1),
    "ready": ("bool", 1),
    "affordable": ("bool", 1),          # the bot can pay the spell's cost now (SpellInfo::CalcPowerCost with the bot's modifiers)
    "has_aura": ("bool", 1),
    "has_my_aura": ("bool", 1),   # inside a quantifier: the element carries the aura cast by the bot itself; (id, ms): with more than ms left
    "aura_stacks": ("int", 1),
    "aura_charges": ("int", 1),               # the charges left on the bot's own aura (Opportunity 195627)
    "effect_value": ("int", 2),         # (spell, effect index): the effect's amount as the bot would cast it now (SpellEffectInfo::CalcValue with the bot as caster); 0 for an unknown spell or index
    "find_aura": ("bool", 1),
    "has_mechanic": ("bool", 1),
    "buffs_on_self": ("int", 0),
    # enemies
    "enemies_within": ("int", 1),
    "attackers": ("int", 0),
    "fightable_attackers": ("int", 0),
    "alive_nearby_enemies": ("int", 0),
    # item 266: a unit *selection* as well as a predicate, so the `at <ptr-gate>` action target
    # production (dslcheck.py) accepts it; as a predicate it is its own truthiness.
    "enemy_without_my_aura": ("ptr", 1),
    # the boss-sized enemy (40 yd, 20x the bot's health) whose copy of the bot's aura arg0 has at most arg1 ms left
    "boss_missing_my_aura": ("ptr", 2),
    # target
    "victim": ("ptr", 0),
    "victim_info": ("ptr", 0),
    "victim_hp": ("int", 0),
    "victim_max_hp": ("int", 0),
    # The bot's victim is an encounter's walking add (a spread add of a policy of its map), alive and on the move:
    # a slow, root, stun or knockback rule holds it away from where it walks.
    "victim_walking_add": ("bool", 0),
    "own_summon_distance": ("int", 1),        # yards from the bot's own live summon (creature entry) to its victim; -1 when none
    "own_summon_enemies": ("int", 2),         # hostile in-combat units within N yd of the bot's own live summon (creature entry); -1 when none
    "own_summon_allies": ("int", 2),          # alive group members within N yd of the bot's own live summon (creature entry); -1 when none
    "own_summon_count": ("int", 1),           # the bot's own live summons of the creature entry within 100 yd
    "victim_distance": ("int", 0),            # yards from the bot to its victim, edge to edge
    "summons_fit": ("bool", 1),               # the victim lives within N yd and no unpulled creature notices summons called at the bot
    # The victim carries a movement slow from anyone (a second slow changes nothing: the strongest one holds).
    "victim_slowed": ("bool", 0),
    # The victim's stun diminishing level (0 none).
    "victim_stun_dr": ("int", 0),
    # The victim carries an aura of `DispelType` `Args[0]` the bot's dispel takes off: a beneficial one on an enemy
    # (`target_dispellable(9)`: an enrage, for Soothe, Shiv or Tranquilizing Shot), a harmful one on a friend.
    "target_dispellable": ("bool", 1),
    "interruptible_caster": ("ptr", 0),
    # Item 344: the body reads `Args[0]` (in-pvp, prefer an enemy healer) and defaults the range, so
    # the minimum is one; a bare `kick_target` still parses as a *target* (a gate is only checked
    # for arity when it is *called*) and then means the engine's argument-less pick.
    "kick_target": ("ptr", 1),
    "untaunted_enemy": ("ptr", 0),
    # The tank's threat view: `target_loose` - the bot's victim is hitting a party member other than the
    # bot and carries no taunt aura of the bot's; `loose_enemies(range)` - how many enemies within `range`
    # yards are hitting a party member other than the bot.
    "target_loose": ("bool", 0),
    "loose_enemies": ("int", 1),
    # group
    "group_tank": ("ptr", 0),
    "group_members": ("int", 0),
    "group_lowest_hp_pct": ("int", 0),
    "lowest_hp_on_map": ("ptr", 0),
    "dead_member": ("ptr", 0),
    "dead_member_priority": ("ptr", 0),
    # Item 344: the body reads `Args[0]` as the debuff's `DispelType` (1 magic, 2 curse, 3 disease,
    # 4 poison) - without it the gate can only answer "any dispellable debuff", the coarse pick the
    # typed scan exists to avoid.
    "dispel_candidate": ("ptr", 1),
    "lowest_mana_caster": ("ptr", 0),
    # ---------------------------------------------------------------------------------------
    # The `native` rotation's own surface (roadmap item 266, follow-on 2: `bot_rotation` +
    # `bot_rotation_condition` re-expressed as DSL rows).  One gate per native column - the
    # emitter
    # refused rather than emitting a predicate this table does not declare.  The comparing gates are
    # value gates: the emitter always spells the comparison out (`self_hp_pct <= 35`), never a bare
    # boolean.
    # ---------------------------------------------------------------------------------------
    "self_level": ("int", 0),                 # `bot_rotation`.`min_level`
    "self_aura_remaining": ("int", 1),        # `self_aura_remaining_max_ms` (ms on the bot's aura)
    "self_aura_amount_hp_pct": ("int", 2),    # effect N's amount of the bot's aura, percent of its maximum health
    "self_power": ("int", 0),                 # `min_power` / `max_power` (the bot's primary power)
    "target_hp_pct": ("int", 0),              # `target_hp_max` / `target_hp_min` (the step's target)
    # Item 766: the step's target's projected health percent `Bot.Heal.PredictMs` ahead - its health now,
    # minus its net damage rate (damage taken minus healing received over the last 5 s) times the
    # look-ahead, minus the enemy casts and melee swings that land on it within the look-ahead. Equals
    # `target_hp_pct` with the key at 0. A `party_member` rule's `target_projected_hp_pct <= N` is its band.
    "target_projected_hp_pct": ("int", 0),
    # Item 995: the enemy damage landing on the step's target within N ms, % of its max health - the
    # cast bars of the engaged enemies and the casts their SmartAI timers predict (UPDATE_IC, HEALTH_PCT).
    # `lead_absorb` / `lead_external` / `lead_heal` read the `Bot.Heal.LeadMs.*` key of that action type.
    "target_incoming_pct": ("int", 1),
    "target_aura": ("bool", 1),               # `target_aura` (`target_aura_missing` = `not target_aura(id)`)
    "target_aura_stacks": ("int", 1),         # `target_aura_stacks`
    "target_aura_remaining": ("int", 1),      # `target_aura_remaining_max_ms`
    "target_enemies_within": ("int", 1),      # `min_targets` / `max_targets` / `pile_targets` (hostiles
                                              # within N yards of the step's target)
    "target_distance": ("int", 0),            # `min_range` (yards to the step's target)
    # A step with no `bot_rotation_condition` row takes the engine's own derived default
    # (`BotRotationMgr.cpp`: `DefaultGatesPass` / `DefaultGateResult`).  Each gate below is one
    # of those decisions, and each folds the spell-data half of its clause (is the spell
    # positive? a heal? a periodic-damage spell? does it apply a weapon enchant? a rogue
    # poison?) so that one AND-set of `not <gate>(id)` expresses both the positive and the
    # negative branch the engine takes.
    "own_aura_up": ("bool", 1),               # DefaultGateResult::OwnAuraUp
    "weapon_imbued": ("bool", 1),             # DefaultGateResult::WeaponImbued
    "poison_class_up": ("bool", 1),           # DefaultGateResult::PoisonAlreadyUp
    "heal_not_needed": ("bool", 1),           # DefaultGateResult::HealNotNeeded (>= 90 % hp)
    "dot_still_running": ("bool", 1),         # DefaultGateResult::DotStillRunning
    # pvp
    "in_battleground": ("bool", 0),
    "in_arena": ("bool", 0),
    "under_player_attack": ("bool", 0),
}

# ---- item 810: the target blocks' bot facts (the target layer's source answers them) ----
GATES.update({
    "caught":                      ("bool", 0),   # a travelling bot an attacker has caught
    "reach":                       ("int",  0),   # yd: the engage stand-off, else melee
    # Item 813: the grab_and_go situation's leaving phase holds (after the grab with an attacker still on
    # the bot, or a break-off from one too strong to fight) and the bot is not fighting back. Read by the
    # grab_and_go target block (it yields) and by the rotation's `_shared/leaving_<class>.dsl` kit.
    "leaving":                     ("bool", 0),
    # The questing pack retreat is under way (`BotQuestMgr::IsRetreating`); the
    # `_shared/leaving_<class>.dsl` kit runs on `leaving or retreating`.
    "retreating":                  ("bool", 0),
    # The approach situation holds outside an avoid creature's aggro reach of the lane (`BotTargetMgr` lane planner).
    "approach_hold":               ("bool", 0),
})

# ---- item 266: Voidspark's demanded gate surface (mapper emits; engine answers) ----
GATES.update({
    # self / bot
    "is_casting":                  ("bool", 0),
    "is_in_instance":              ("bool", 0),
    "max_hp":                      ("int",  0),   # the bot's own max health
    "cd_remaining":                ("int",  1),   # ms, arg = spell id
    "ready_ms":                    ("int",  1),   # ms the spell has been ready in this combat (0 on cooldown or out of combat), arg = spell id
    "movement":                    ("int",  0),   # raw MovementState bitmask
    "movement_is_mounted":         ("bool", 0),   # derived off `movement`
    "movement_is_flying":          ("bool", 0),   # derived off `movement`
    # group / party
    "group_tank_guid":             ("int",  0),
    "group_tank_hp":               ("int",  0),
    "group_tank_max_hp":           ("int",  0),
    "group_has_mechanic":          ("bool", 1),
    "lowest_mana_caster_hp":       ("int",  0),
    "lowest_hp_on_map_role":       ("int",  0),   # bare field read: the picked member's role,
                                                  # compared against tank/healer/damage/unknown
    # enemies
    "interruptible_caster_guid":   ("int",  0),
    "melee_attackers_within":      ("int",  1),   # arg = yards
    "enemy_without_my_aura":       ("ptr",  1),   # reclassified from ("bool",1): also a target
    "boss_missing_my_aura":        ("ptr",  2),   # arg0 = aura id, arg1 = ms left; a boss-sized enemy, also a target
    # pet
    "pet_guid":                    ("int",  0),
    "pet_hp_pct":                  ("int",  0),
    "find_pet_aura":               ("bool", 1),
    "pet_can_bloodlust":           ("bool", 0),
    "lust_caster":                 ("bool", 0),   # this bot is its group's raid haste caster (one per group, none while a member is exhausted)
    "potion_waits_for_lust":       ("bool", 0),   # the party keeps the damage potion for its planned raid haste or for a boss it reaches soon
    "burst_waits_for_stand":       ("bool", 0),   # the party keeps a ready 90 s major cooldown for a stand: the pack does not stand yet, or a later fight is worth the wait
    "burst_waits":                 ("bool", 1),   # arg = spell id; the same with that spell's cooldown
    "burst_in_ms":                 ("int", 1),    # arg = spell id; ms until the bot's next press of it in the party's burst plan, 0 while its window is there, -1 when none is known
    "boss_near":                   ("bool", 1),   # arg = spell id; an encounter boss's first blow comes within 15 percent of the spell's recovery: it is kept for him
    "target_lives":                ("bool", 1),   # arg = spell id; false on a member's prison, and on a target that dies before the spell has done its work while another enemy beside it lives on
    "boss_fight":                  ("bool", 0),   # in combat with an encounter in progress, a boss victim, or (outside a raid) a victim of 10x the bot's health
    "keystone_running":            ("bool", 0),   # the bot's map runs a Mythic Keystone (its challenge mode past the countdown)
    "keystone_start_ms":           ("int", 0),    # the time left of a Mythic Keystone's countdown before the timer starts, 0 outside it
    "encounter_in_progress":       ("bool", 0),   # the bot's instance has an encounter boss's fight in progress
    "boss_reserve":                ("bool", 1),   # arg = spell id; the spell is held for the next boss: out of a boss fight in an instance, a raid haste spell while a boss is left, another spell while the next boss is nearer than its cooldown (no guided run: every non-boss fight)
    "prepull_opener":              ("bool", 1),   # arg = spell id; the run's boss pre-pull countdown is on and the spell, started now, lands at the openers' moment
    "pet_aura_remaining":          ("int",  1),   # local://voidspark266-undeclared-names.txt - arg = spell id; find_pet_aura(id)->remaining.count() (ShouldBarbedShot / ShouldWildThrash)
    "pet_is_summon_of":            ("bool", 1),   # arg = summon spell id; 1 iff the bot's pet entry == that spell's SUMMON_PET MiscValue (Pet::Create sets the entry synchronously; the spellbook pet_has_spell reads is filled async)
    "areatrigger_active":          ("bool", 1),   # arg = spell id; 1 iff the bot owns an area trigger created by that spell (Unit::GetAreaTrigger) - Efflorescence 145205
    "pet_has_spell":               ("bool", 1),   # local://voidspark266-undeclared-names.txt - arg = spell id; closes the two-emitter pet idiom (does the pet's own spellbook have it?)
    "charges":                     ("int",  1),   # local://voidspark266-undeclared-names.txt - arg = spell id; the bot's banked charges (BARBED_SHOT >= 2, ShouldBarbedShot)
    "in_flight":                   ("int",  1),   # args = spell ids (up to 8); the bot's own launched casts of those ids whose missile has not hit yet (SPELL_STATE_LAUNCHED with travel time on its event queue) - SimulationCraft hot_streak_spells_in_flight
    # value-helper selectors (pointer gates; action targets via `at`, §5)
    "lowest_friend":               ("ptr",  0),
    "lowest_friend_hp_pct":        ("int",  0),
    "cc_target":                   ("ptr",  0),
    "prescience_target":           ("ptr",  0),
    # The group's top recent damage dealer (pets included; not the bot, a tank or a healer) within 40 yd that carries
    # no aura `Args[0]` from any caster (Power Infusion's target).
    "top_damage_ally":             ("ptr",  1),
    # The group member within Args[1] yd of the bot whose Args[0]-yard circle holds the most alive group members (a ground
    # area heal's centre), and that member count.
    "ally_cluster":                ("ptr",  2),
    "ally_cluster_count":          ("int",  2),
    # The spot within Args[1] yd of the bot whose Args[0]-yard circle holds the member with the least health and the most
    # others (a `cast_at` target: the spell lands on the spot), and that member count.
    "ally_link":                   ("ptr",  2),
    "ally_link_count":             ("int",  2),
    # The fighting enemy within Args[1] yd and line of sight of the bot whose Args[0]-yard circle holds the most fighting
    # enemies (a targeted area spell's aim at a drawn pack: Keg Smash), and that count, the centre included; Args[2] = 1
    # counts only the enemies the bot has no threat on yet (a tag's aim).
    "enemy_cluster":               ("ptr",  2),
    "enemy_cluster_count":         ("int",  2),
    # The fighting enemy with the most health left within Args[0] yd, in sight and in front of the bot (a spell that pays out after
    # some seconds: Execution Sentence).
    "healthiest_enemy":            ("ptr",  1),
    # The creature that fights the party between Args[0] (reach to reach) and Args[1] yd from the bot, in sight, and that the
    # bot has not struck: one that shoots or casts from where it stands first, then the nearest (a tank's ranged strike).
    "unstruck_enemy":              ("ptr",  2),
    # The creature within Args[0] yd and sight of the bot that strikes the whole party for as long as it lives (`BotAI::BurnsParty`): the
    # bot's victim when it is one, else the one with the least health left.
    "burning_enemy":               ("ptr",  1),
    # Whether the bot strikes such a creature on instead of healing itself for Args[0] percent of its health (`BotTargetPlan::StrikesOn`).
    "burner_first":                ("bool", 1),
    "victim_takes_area":           ("bool", 0),   # area damage reaches the bot's victim (no area immunity)
    # The most fighting enemies one of the bot's shapes strikes at its facing now (BotPackFacing::Struck): a cone of
    # Args[0] yd and Args[1] degrees (90 when absent), and its recent cone and line abilities (BotAI::PackShapes).
    "enemies_in_front":            ("int",  1),
    "hammer_of_justice_target":    ("ptr",  0),
    "hamstring_target":            ("ptr",  0),
    # The unit the encounter tactic step casts at (BotRotationMgr::RunEncounterTactics); none outside that step.
    "tactic_target":               ("ptr",  0),
    # The boss of the bot's run's pre-pull phase (the countdown before a boss pull); none outside it.
    "prepull_target":              ("ptr",  0),
    # The instance controller's external order the bot holds (accepted, unfired): 1, its spell, and the member to protect.
    "assigned_external":           ("bool", 0),
    "assigned_external_spell":     ("int",  0),
    "assigned_external_target":    ("ptr",  0),
    # The instance controller's dispel order the bot holds (accepted, unfired): 1, its spell, and the member to dispel.
    "assigned_dispel":             ("bool", 0),
    "assigned_dispel_spell":       ("int",  0),
    "assigned_dispel_target":      ("ptr",  0),
    # What that aura's ticks still take from its bearer until it ends, % of the bearer's maximum health.
    "assigned_dispel_loss_pct":    ("int",  0),
    # The enemy the spell `Args[0]` takes the enrage off now: the party's removals shared out, held while deaths near it add stacks.
    "enrage_target":               ("ptr",  1),
    # ms until the enrages of the enemies on the bot add N % of one creature's damage together (deaths near them add stacks); 0 while they
    # do, -1 when no death to come brings it
    "enrage_surge_ms":             ("int",  1),
    # Another living member of the party within 40 yd knows the spell.
    "party_knows":                 ("bool", 1),
    # The instance controller's group cooldown order the bot holds (accepted, unfired): its spell.
    "assigned_group_cooldown_spell": ("int", 0),
    "dispel_target":               ("ptr",  0),
    "dispel_curse_poison":         ("ptr",  0),
    "dispel_disease_poison":       ("ptr",  0),
    # Item 353: Detox's ordered three-type walk (disease, poison, magic) - the family's `if (!m)
    # m = dispel_candidate(Disease); …` chain has no single-argument spelling, so the ordered
    # selector is its own gate (the engine's `FindDispelTarget` with the family's own order).
    "dispel_disease_poison_magic": ("ptr",  0),
    "dispel_magic_poison":         ("ptr",  0),
    "dispel_magic_disease_poison": ("ptr",  0),
    "dispel_magic_curse":          ("ptr",  0),
    "dispel_curse":                ("ptr",  0),
    # `<selector>_<field>` reads of a pointer gate (mapper spec §2.3): the family reads one field
    # off the unit its own selector picked.  Provenance: local://voidspark266-undeclared-names.txt.
    "kick_target_guid":            ("int",  0),   # local://voidspark266-undeclared-names.txt - ctx.bot.kick_target().guid (ShouldSolarBeam)
    "hamstring_target_hp":         ("int",  0),   # local://voidspark266-undeclared-names.txt - PickHamstringTarget(ctx).hp (Warrior ShouldHamstring x2)
    "lowest_mana_caster_guid":     ("int",  0),   # local://voidspark266-undeclared-names.txt - the picked caster's guid (ShouldInnervate / ShouldSourceOfMagic / ShouldSymbolOfHope)
    "lowest_mana_caster_mana":     ("int",  0),   # local://voidspark266-undeclared-names.txt - the picked caster's CURRENT mana - its own row, NOT an alias of `_max_mana`: the family's fraction is `mana * 100 / max_mana` (ShouldInnervate / ShouldSymbolOfHope / ShouldManaTideTotem)
    "lowest_mana_caster_max_mana": ("int",  0),   # local://voidspark266-undeclared-names.txt - the picked caster's max mana (ShouldInnervate / ShouldSymbolOfHope / ShouldManaTideTotem)
    "lowest_friend_guid":          ("int",  0),   # local://voidspark266-undeclared-names.txt - PickHealTarget(ctx).guid (ShouldLayOnHands / ShouldBindingHeal)
    "lowest_friend_valid":         ("bool", 0),   # local://voidspark266-undeclared-names.txt - PickHealTarget(ctx).valid (ShouldBlessingOfProtection)
    "victim_info_x":               ("int",  0),   # local://voidspark266-undeclared-names.txt - victim_info->x, the bot's own end is `self_pos_x` (ShouldDeathsCaress / ShouldFeralLunge)
    "victim_info_y":               ("int",  0),   # local://voidspark266-undeclared-names.txt - victim_info->y
    "victim_info_z":               ("int",  0),   # local://voidspark266-undeclared-names.txt - victim_info->z
    # element fields for `party_members` (ElementField=true in the engine; declare here so the
    # grammar's name check passes inside `count(party_members, …)`)
    "mana":                        ("int",  0),
    "is_self":                     ("bool", 0),
    "is_ranged":                   ("bool", 0),
    "is_harmful":                  ("bool", 0),
    "dispel_type":                 ("int",  0),   # local://voidspark266-undeclared-names.txt - the element aura's own dispel class (`GetSpellInfo()->Dispel`)
    "dispellable":                 ("bool", 1),
    # a `party_members` element carries a harmful aura of dispel type N, dispellable now, that deals periodic damage
    "dispellable_dot":             ("bool", 1),
    # the lowest health % the enemies' physical periodic damage on a `party_members` element (bleeds) leaves it, the healing it
    # receives counted; 100 without any
    "physical_aura_lowest_pct":    ("int",  0),
    # item 995: a `party_members` element's predicted incoming damage within N ms (% of its max health)
    "incoming_pct":                ("int",  1),
    # item 1033 phase C: the survival projection's consumers (`Bot.Timeline.ExternalReserve|PredictedDefensive|GroupCooldown`;
    # each reads false/0 with its key at 0). `deadly`/`deadly_by_ability`/`external_claimed` are `party_members` element fields.
    "self_deadly":                 ("bool", 0),   # the bot's own projection is deadly (after the claimed externals)
    "target_external_claimed":     ("bool", 0),   # a party external or defensive already claims the step target's predicted hit
    # a group cooldown stands for this window, or a party healer still has the first call; in a dungeon party out of a boss fight also
    # until the damage has landed, and for the bot's next cooldown 45 s after its last one unless two members are at 40 % or less
    "group_cooldown_claimed":      ("bool", 0),
    "defensive_held":              ("bool", 0),   # the rule's own defensive is kept for the party's next raid damage window
    "stance_due":                  ("bool", 1),   # arg = spell id; a blow ahead of the bot in a party of five would leave it near death without that stance
    # what the enemy periodic damage on the bot of dispel type N (0: any) takes until it ends or is expected dispelled (% of its
    # maximum health), and the lowest health % all of it leaves the bot
    "aura_loss_pct":               ("int",  1),
    "aura_lowest_pct":             ("int",  0),
    # the physical damage due on the bot within N ms (swings, attackers walking in, bleeds; % of its maximum health before absorbs), and
    # `marked_hit_pct` over the physical hits only
    "physical_loss_pct":           ("int",  1),
    "magic_loss_pct":              ("int",  1),
    "marked_physical_pct":         ("int",  1),
    # how long the longest harmful aura an enemy channels on the bot still runs (0: none)
    "hostile_channel_ms":          ("int",  0),
    "deadly_count":                ("int",  0),   # party members projected deadly within the horizon
    # the sum over the party's members of each one's projected health loss within N ms (% of that member's maximum health:
    # casts, swings in reach and of the attackers walking in, periodic damage on the member, on the health scale)
    "party_incoming_pct":          ("int",  1),
    # the sum over the party's members within 40 yards of the damage each one took in the last N ms, the absorbed part
    # included (% of that member's maximum health; the core keeps 10 s)
    "party_taken_pct":             ("int",  1),
    # the health the party's members really lost in the last 5 s, absorbs and Stagger left out (% of each one's maximum, summed)
    "party_lost_pct":              ("int",  0),
    # ms until the first damage of the next ability that takes N % or more of the maximum health of two members other than the
    # tank (a cast in progress or one its caster's timer starts within Bot.Timeline.HorizonMs); 0 while it ticks, -1 with none;
    # (N, M): only an ability one of whose hits takes M % or more at once
    "party_hit_ms":                ("int",  1),
    # the attackers on a party member, out of their reach, that arrive within N ms
    "pack_arrivals":               ("int",  1),
    # a `party_members` element's projected health and its projected health loss within N ms (BotRotationMgr::ProjectedHealthPct)
    "projected_hp_pct":            ("int",  0),
    "projected_loss_pct":          ("int",  1),
    "group_cooldown_members":      ("int",  0),   # Bot.Timeline.GroupCooldownMembers (99 with the key off)
    # Milliseconds until the engaged boss's next raid damage window lands; -1: none pending, or it lands in the pull's first 20 s
    "raid_damage_ms":              ("int", 0),
    "trinket_held":                ("bool", 0),   # the bot's trinket that shields every member is planned for a later raid damage window it would not be back for
    # ms until the next boss cast at the bot as its victim lands with N % of its maximum health or more (before its own absorbs,
    # Stagger and reductions), over the boss's pending events and declared casts; -1 with none known
    "tank_hit_ms":                 ("int", 1),
    "magic_tank_hit_ms":           ("int", 1),
    "touch_shell_ms":              ("int", 1),
    # reflectable(N): a spell of the dungeon guide's `reflect` lines ends within N ms and is, or more likely than not will be, aimed at the bot
    "reflectable":                 ("bool", 1),
    # the hardest hit a boss script has already aimed at the bot (a mark it carries) that lands within N ms (% of its maximum health,
    # after the reductions that stand, before absorbs), and the ms until the next hit that is or can be aimed at it among several
    # players picked at random (-1 with none declared)
    "marked_hit_pct":              ("int", 1),
    "random_hit_ms":               ("int", 0),
    "raid_cooldown_window":        ("bool", 0),   # an encounter raid damage event's window (BotEncounter::RaidCooldownWindow)
    "deadly":                      ("bool", 0),
    "deadly_by_ability":           ("bool", 0),
    "external_claimed":            ("bool", 0),
    "self_rooted":                 ("bool", 0),   # an enemy root holds the bot
    # an enemy root holds the bot (or the `party_members` element) in an area strike it has to be freed from now to leave in time
    "held_in_strike":              ("bool", 0),
    "impact_stuck":                ("bool", 0),   # a party member stands still in a pending impact it has to have walked out of
})

# --------------------------------------------------------------------------------------------
# The names a quantifier element is *read* through: inside `any(<set>, expr)` / `count(<set>,
# expr)` / `first(<set>, expr)` a bare name in this set answers the element's own value
# (`BotRotationMgr.cpp`'s `ElementField`, reached before the scalar path by `Evaluate`); every
# other bare name falls through to the bot (`self_guid` inside a member quantifier is the bot's
# own guid, which is why this cannot be checked from the grammar - a scope-aware refusal would
# refuse `any(party_members, guid != self_guid)`, which is correct).
#
# That asymmetry is exactly why the set is declared here and cross-checked: when the family reads
# a *member* field the engine has no element case for, the mapper emits a bare name that looks
# like the bot's own gate and the rule silently reads the bot. `role` (party member role) and
# `is_casting` (party member casting) were that defect - the Holy Paladin's Blessing of Sacrifice
# rule and the Shaman's Bloodlust double-cast guard both read the bot instead of the member, and
# no surface said so. `dslcheck.py --check-engine` compares this set against the engine's own
# `GATES[]` rows whose third column is `true`, so a name declared here that the engine does not
# answer (or an element field the engine grows that this file does not declare) is reported.
# --------------------------------------------------------------------------------------------
ELEMENT_FIELDS: frozenset[str] = frozenset((
    # the element's own unit
    "hp", "max_hp", "hp_pct", "guid", "alive", "mana",
    "is_self", "is_ranged", "is_harmful", "role", "is_casting",
    # the element's aura / cast
    "spell_id", "stacks", "remaining_ms", "dispel_type", "dispellable", "dispellable_dot", "physical_aura_lowest_pct",
    # item 810: a target block's candidate (the target layer's source answers them)
    "distance", "pack", "is_objective", "incoming_pct",
    # a party member's projection
    "projected_hp_pct", "projected_loss_pct",
    # item 1033 phase C
    "deadly", "deadly_by_ability", "external_claimed",
    # a party member stands still in a pending impact it has to have walked out of
    "impact_stuck", "held_in_strike",
))
