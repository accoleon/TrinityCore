"""accept.py DB: the check, a line a boss fight: the first 10 and 20 s of the party's damage against its route's log, the opened burst window and the pack then, the fight, the strikes of Raging Squall 1235641, every death with
second, member, spec and killer."""
from opening import *
import json, math
LOG = {'blood': 'blood', 'log-24460440': 'log-24460440'}; SQ = 1235641
db = sys.argv[1]; d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); rows = C.defaultdict(list)
def first(s, w, n): return sum(x[3] for x in s.dmg if w[0] <= x[0] < w[0] + n) / 1e6
for route in LOG:
    L = load_ref(route); F0 = fights(L)
    for s in load_ours(db, route):
        F = fights(s)
        for e in (244100, 246404):
            if e not in F: continue
            w = F[e]; a = s.st + w[0] * 1000; u = next(k for k, v in s.ent.items() if v == e)
            won = [(json.loads(p), t) for p, t in d.execute("select payload,t from event_row where instance_id=? and type='burst_window' and t between ? and ? order by t", (s.inst, a - 5000, a + 25000))]
            o, ot = next(((p, t) for p, t in won if p.get('anchor_id') == e and p['result'] == 'opened'), ({}, a))
            cb = d.execute('select begin_ms,end_ms,end_hp from creature_combat where instance_id=? and unit=? order by coalesce(end_ms,begin_ms)-begin_ms desc limit 1', (s.inst, u)).fetchone()
            res = d.execute('select e.result from encounter_target t join encounter e on e.id=t.encounter where e.instance_id=? and t.entry=? order by t.damage_all desc limit 1', (s.inst, e)).fetchone()
            sq = [(round((t - a) / 1000, 1), g, bool(k)) for t, g, k in d.execute('select t,guid,killed from damage_taken where instance_id=? and spell=? and t>=? order by t', (s.inst, SQ, a))]
            twice = sum(1 for i, x in enumerate(sq) for y in sq[:i] if x[1] == y[1] and x[0] - y[0] < 4)
            f = (cb[1] - cb[0]) / 1000 if cb and cb[1] else None; r = [first(s, w, n) / first(L, F0[e], n) for n in (10, 20)]
            rows[route, e].append((r, f if res and res[0] == 'kill' else None, o.get('pack'), len(sq), twice, len(s.dead)))
            print(f"{BOSS[e]:18} {route:12} {s.name} 10 s {r[0]:.2f} 20 s {r[1]:.2f} | window {(ot-a)/1000:+.1f} s pack {o.get('pack')} {o.get('at_tank')} of {o.get('fighting')} | fight {f} {res and res[0]} (log {F0[e][1]-F0[e][0]:.0f}) | squalls {[x[0] for x in sq]} within 4 s {twice} | dead {[(round(x[0]-w[0]), x[2]) for x in s.dead]}")
for (route, e), v in rows.items():
    k = sorted(x[1] for x in v if x[1]); print(BOSS[e], route, 'kills', len(k), 'of', len(v), 'median fight', st.median(k) if k else None, '| 20 s', ' '.join(f'{x[0][1]:.2f}' for x in v), '| pack at the window', sum(x[2] in ('gathered', 'worn') for x in v), 'of', len(v), '| squall strikes', sum(x[3] for x in v), 'twice', sum(x[4] for x in v), '| deaths', sum(x[5] for x in v))
