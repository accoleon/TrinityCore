strategy native
spec 254
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_hunter.dsl

# step 0: 147362 Counter Shot
include _kits/kick.dsl 147362 18
# step 1: 109304 Exhilaration
# Item 1033: the personal defensive on the bot's own deadly projection (any source; skipped when a claimed external lifts it above the floor), ahead of the HP-threshold row below.
# A hit already aimed at the bot (a mark it carries).
include _kits/defend_marked.dsl 264735 264735 60
include _kits/defend_deadly.dsl 109304 10
include _kits/defend_hp.dsl 109304 10 45
# Tranquilizing Shot 19801 on an enraged enemy: it removes the enrage.
include _kits/soothe_enrage.dsl 19801
# step 2: 288613 Trueshot
include _kits/buff.dsl 288613 10
# the Moonlight Chakram override 1264949 while its aura 1264946 is up (Trueshot or Takedown); the Trueshot rule above never matches while 288613 is up.
when knows(1264949) and ready(1264949) and in_combat and own_aura_up(1264946) -> cast 1264949
# step 3: 260243 Volley
include _kits/buff.dsl 260243 10
# step 4: 212431 Explosive Shot
include _kits/buff.dsl 212431 10
# step 5: 257620 Multi-Shot, on three or more enemies around the victim (Trick Shots); on fewer the single-target shots below deal more
when knows(257620) and target_enemies_within(10) >= 3 and self_level >= 10 and ready(257620) and in_combat and not own_aura_up(257620) and not weapon_imbued(257620) and not poison_class_up(257620) and not heal_not_needed(257620) and not dot_still_running(257620) -> cast 257620
# step 6: 53351 Kill Shot
include _kits/buff.dsl 53351 42
# step 7: 257044 Rapid Fire
include _kits/buff.dsl 257044 10
# step 8: 19434 Aimed Shot
include _kits/buff.dsl 19434 10
# step 9: 2643 Multi-Shot, on three or more enemies around the victim (Trick Shots); on fewer the single-target shots below deal more
when knows(2643) and target_enemies_within(10) >= 3 and self_level >= 23 and ready(2643) and in_combat and not own_aura_up(2643) and not weapon_imbued(2643) and not poison_class_up(2643) and not heal_not_needed(2643) and not dot_still_running(2643) -> cast 2643
# step 10: 185358 Arcane Shot
include _kits/buff.dsl 185358 10
# step 11: 56641 Steady Shot
include _kits/buff.dsl 56641 10
