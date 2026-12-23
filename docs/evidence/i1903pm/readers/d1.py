"""The projection's single-target party damage (d1) before each boss against the damage the party then dealt it a second."""
from lib import *
for P in parties():
    C = [(t, x) for t, _, _, x in P.db.kind_rows("Group", "pull", ("capacity",), P.start, P.last, 3) if x.get("instance_id") == P.instance and x.get("d1")]
    for name, o, e, res in bosses(P):
        hp = P.db.q("select max(t.max_health),max(t.damage_players) from encounter e join encounter_target t on t.encounter=e.id where e.run_id=3 and e.instance_id=? and e.opened_ms=? and t.name=e.name", P.instance, o)[0]
        d = [x for t, x in C if t < o][-1]
        print(P.suffix, P.level, name[:9], f"d1 {d['d1']/1e3:.0f}k mult {d['damage_mult']:.2f} lust {d['lust']} actual {hp[1]/(e-o):.0f}k ratio {hp[1]/(e-o)*1e3/d['d1']:.2f}")
