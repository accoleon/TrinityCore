strategy native
spec 100008
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_mage.dsl
#
# Conjured items (roadmap item 668, 471 Phase 4a): inside a rest, with no food or drink in the bags,
# conjure some - 190336 casts 116136 solo (Conjured Mana Pudding 80610, food and drink at once) and
# the recovery rules above then use it. Only inside a rest (user 2026-10-27): the rest holds the bot
# still for the 3 s cast.
include _kits/rest_food.dsl 190336
#
# Party table (roadmap item 869, 471 Phase 4b): at an LFG run's first gather, before the first pull,
# place the Refreshment Table - in a group 190336 casts 167145 (GO 233282, 50 charges, party only),
# and the dungeon manager has each member take its Conjured Mana Bun 113509 from it. `first_gather`
# turns false once this bot has placed its object for the run, so the table goes down once per run.
include _kits/gather_self.dsl 190336

# step 0: 319836 Fire Blast
include _kits/buff.dsl 319836 2
# step 1: 1459 Arcane Intellect
when knows(1459) and self_level >= 8 and ready(1459) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(1459)) -> cast 1459 self
# step 2: 116 Frostbolt
include _kits/buff.dsl 116 1
# step 3: 1449 Arcane Explosion - only with an enemy inside its 10-yard radius (SpellEffect 281175, SpellRadius 13)
when knows(1449) and self_level >= 6 and ready(1449) and in_combat and enemies_within(10) >= 1 and not own_aura_up(1449) and not weapon_imbued(1449) and not poison_class_up(1449) and not heal_not_needed(1449) and not dot_still_running(1449) -> cast 1449
