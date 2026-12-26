"""accept.py DB: the task's check: each boss's first 10 s against the log, the state of the pack at the opened burst window, his fight, the health he lost beside the damage rows, deaths."""
from opening import *
import json
L = load_ref('blood'); F0 = fights(L)
def first10(s, w): return sum(x[3] for x in s.dmg if w[0] <= x[0] < w[0] + 10) / 1e6
db = sys.argv[1]; d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); rows = C.defaultdict(list); gathered = opened = 0
for s in load_ours(db, 'blood'):
    F = fights(s)
    for e in (241812, 244100, 246404):
        if e not in F: continue
        w = F[e]; a = s.st + w[0] * 1000
        if e != min(F, key=lambda k: F[k][0]): continue
        won = d.execute("select payload,t from event_row where instance_id=? and type='burst_window' and t between ? and ? order by t", (s.inst, a - 5000, a + 25000)).fetchall()
        j = next(((json.loads(p), t) for p, t in won if json.loads(p).get('anchor_id') == e and json.loads(p)['result'] == 'opened'), (None, 0))
        u = next(k for k, v in s.ent.items() if v == e)
        cb = d.execute('select begin_ms,end_ms,end_hp from creature_combat where instance_id=? and unit=? order by end_ms-begin_ms desc limit 1', (s.inst, u)).fetchone()
        enc = d.execute('select t.damage_all,t.damage_players,e.result from encounter_target t join encounter e on e.id=t.encounter where e.instance_id=? and t.entry=? order by t.damage_all desc limit 1', (s.inst, e)).fetchone()
        r = first10(s, w) / first10(L, F0[e]); o = j[0] or {}; opened += 1
        ok = o.get('pack') in ('gathered', 'worn') ; gathered += ok
        fight = (cb[1] - cb[0]) / 1000 if cb and cb[1] else None
        rows[e].append((r, fight if enc and enc[2] == 'kill' else None))
        dead = [(round(x[0] - w[0]), x[2]) for x in s.dead]
        print(f"{BOSS[e]:20} {s.name} first 10 s {r:.2f} | window at {(j[1]-a)/1000:.1f} s pack {o.get('pack')} at tank {o.get('at_tank')} of {o.get('fighting')} | fight {fight} {enc and enc[2]} | lost {enc and round(enc[0]/1e6)} M rows {enc and round(enc[1]/1e6)} M | dead {dead}")
print('burst with the pack at the boss', gathered, 'of', opened)
for e, v in rows.items():
    k = [x[1] for x in v if x[1]]; print(BOSS[e], 'first 10 s', ' '.join(f'{x[0]:.2f}' for x in v), 'median fight', st.median(k) if k else None, 'log', round(F0[e][1] - F0[e][0]))
