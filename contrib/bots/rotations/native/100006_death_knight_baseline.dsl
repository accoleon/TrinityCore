strategy native
spec 100006
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_death_knight.dsl
# Death Strike 49998: the Death Knight's self-heal (25% of the damage taken in the last 5 s) on any spec,
# when hurt and the Runic Power is there.
when in_combat and victim and knows(49998) and self_hp_pct <= 60 and ready(49998) and affordable(49998) -> cast 49998 victim

# step 0: 49576 Death Grip
# Roadmap item 269: the peel. The engine's class-taunt switch is gone - this is the tank's own
# taunt spell, *discovered* from the class's ability data (the DSL token `taunt`) rather
# than named here, and `role == tank` is the same test the deleted switch used.
include _kits/taunt_peel.dsl
include _kits/buff.dsl 49576 5
# step 1: 316239 Rune Strike
include _kits/buff.dsl 316239 1
# step 2: 43265 Death and Decay
include _kits/buff.dsl 43265 3
# step 3: 47541 Death Coil
include _kits/buff.dsl 47541 2
