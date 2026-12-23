strategy native
spec 100005
comment compiled Single Button Assistant rotation + the config's own combat rules
hold_tank_swing 0
out_of_melee_rotation 0

# Hand-maintained: this file is the source (there is no importer). Tune the rules below, then run
# `contrib/bots/rotation-dsl/compile_dsl.py --migration <file>` to regenerate the SQL rows.

include _shared/recovery.dsl
include _shared/racials.dsl
include _shared/trinkets.dsl
include _shared/leaving_priest.dsl

# step 0: 21562 Power Word: Fortitude
when knows(21562) and self_level >= 6 and ready(21562) and any(party_members, hp_pct > 0 and distance <= 40 and not has_aura(21562)) -> cast 21562 self
# 17 Power Word: Shield: on itself against two or more attackers, or once hurt.
when knows(17) and ready(17) and in_combat and not has_aura(17) and (attackers >= 2 or self_hp_pct <= 90) -> cast 17 self
# 2061 Flash Heal: the self-heal at low health, standing still (it has a cast time).
when knows(2061) and ready(2061) and in_combat and self_hp_pct <= 50 and not is_moving -> cast 2061 self
# step 1: 585 Smite
include _kits/buff.dsl 585 1
