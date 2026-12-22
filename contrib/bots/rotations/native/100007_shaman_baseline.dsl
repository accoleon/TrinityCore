strategy native
spec 100007
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_shaman.dsl

# 8004 Healing Surge: the self-heal at low health, standing still (it has a cast time); ahead of the damage rules.
when knows(8004) and self_level >= 4 and ready(8004) and in_combat and self_hp_pct <= 50 and not is_moving -> cast 8004 self
# step 0: 73899 Primal Strike
include _kits/buff.dsl 73899 2
# step 1: 188196 Lightning Bolt
include _kits/buff.dsl 188196 1
# step 2: 192106 Lightning Shield
when knows(192106) and self_level >= 9 and ready(192106) and not has_aura(192106) -> cast 192106 self
