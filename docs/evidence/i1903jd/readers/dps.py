"""dps.py DB [NAME]: each member's damage per second (k/s) in every pull of an encounter, from the encounter report tables (pets under their owner)."""
import sys, sqlite3, collections as C
c = sqlite3.connect(sys.argv[1]); name = sys.argv[2] if len(sys.argv) > 2 else "%"
for e, r, n, a, b, res in c.execute("select id,run_id,name,opened_ms,ended_ms,result from encounter where name like ? order by id", (name,)).fetchall():
    L = (b - a) / 1000
    if L < 60: continue
    who = {g: (w, cl) for g, w, cl in c.execute("select guid,name,class from encounter_player where encounter=?", (e,))}
    d = C.Counter()
    for g, k, s in c.execute("select guid,kind,sum(amount+absorbed) from encounter_spell where encounter=? and kind like 'damage%' and kind not like '%taken%' group by 1,2", (e,)): d[g] += s
    dead = c.execute("select count(*) from encounter_death where encounter=?", (e,)).fetchone()[0]
    print(e, r, n, res, f"{L:.0f} s deaths {dead} party {sum(d.values())/L/1e3:.0f} k/s:", " ".join(f"{who.get(g,('?',0))[0]}({who.get(g,('?',0))[1]}) {v/L/1e3:.0f}" for g, v in d.most_common(5)))
