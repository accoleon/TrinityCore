strategy native
spec 100013
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_evoker.dsl

# step 0: 357208 Fire Breath
include _kits/buff.dsl 357208 1
# step 1: 361469 Living Flame
include _kits/buff.dsl 361469 1
# step 2: 357210 Deep Breath
include _kits/buff.dsl 357210 1
# step 3: 356995 Disintegrate
include _kits/buff.dsl 356995 1
# step 4: 362969 Azure Strike
include _kits/buff.dsl 362969 1
