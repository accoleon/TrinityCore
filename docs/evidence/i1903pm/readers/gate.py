"""Every boss pull: the healer's mana at it, what the overlap question answered in the minute before, and the healer's mana over the boss."""
from lib import *
def mana(P, h, t, w=4000):
    v = P.db.q("select t,json_extract(payload,'$.power_before') from event where guid=? and t between ? and ? and feature='rotation' and type='cast_verified' and json_extract(payload,'$.power_before')>=0 order by abs(t-?) limit 1", h, t - w, t + w, t)
    return v[0][1] if v else None
if __name__ == "__main__":
    for P in parties():
        h = our_healer(P)
        L = [(t, x) for t, _, _, x in P.db.kind_rows("Group", "pull", ("leftover",), P.start, P.last, 3) if x.get("instance_id") == P.instance]
        print("=====", P.suffix, "+%d" % P.level)
        for name, o, e, res in bosses(P):
            print(f" -- {name} {(o-P.start)/1e3:.0f}-{(e-P.start)/1e3:.0f} s {res}")
            prev = None
            for t, x in L:
                if not o - 60000 <= t <= o + 3000: continue
                print(f"    {(t-o)/1e3:6.1f} {x['result']:11} {x.get('why','')} cre {x.get('creatures')} beside {x.get('beside')} yd {x.get('beside_yd') or 0:.0f} kill {x.get('proj_kill_s') or 0:.0f} mana {x.get('healer_mana_pct') or 0:.0f} low {x.get('lowest_hp_pct') or 0:.0f}")
