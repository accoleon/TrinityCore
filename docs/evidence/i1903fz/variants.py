"""usage: uv run --with numpy python variants.py kills.json [N]: the soak rule's other settings, on the seeds the rule was chosen on; none was taken."""
import sys
import run
from run import table
run.SEEDS = (1, 2, 3)
if __name__ == "__main__":
    b = dict(cap=6, spare=1.5, patience=2); long = dict(plain=0, pow=2); V = [{}]
    V += [dict(cap=c) for c in (4, 8)] + [dict(spare=c) for c in (0, 3)] + [dict(patience=c) for c in (1, 3, 6)] + [dict(yard=c) for c in (.01, .1)]                        # the tank's round, the walk's weight
    V += [long, dict(long, next=0), dict(long, cured=0), dict(long, clean=0)] + [dict(wait=6, before=c) for c in (4, 8)]                                                     # what cures and the next bellow add; touches held until it has landed
    V += [dict(heavy=c) for c in (0, .1)] + [dict(heavy=9, light="loss"), dict(light="tank"), dict(tank_hp=.85), dict(heal_yd=99)]                                            # the order of the dispels, the tank's health, the reach of heals
    V += [dict(cap=8, spare=s, patience=p) for p in (4, 6, 8) for s in (1.5, 3, 5)]                                                                                           # longer holds for the tank against bursts
    table([(str(v), dict(places="room", rule="sweep", cfg=dict(b, **v)), {}) for v in V], sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 500)
