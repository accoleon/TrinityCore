"""wave.py DB [RUN]: every key: the death of the last creature that fought by second 60 (the first gather), the Spirit of Hunger's death, wipe, and each member's death with
its second, killer, health of the last seconds and what stood ready. usage: python3 wave.py a.sqlite"""
import sqlite3, sys, json
SP = {268: 'Brewmaster', 62: 'Arcane', 65: 'Holy', 266: 'Demonology', 261: 'Subtlety', 104: 'Guardian', 71: 'Arms', 263: 'Enhancement'}
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); d.text_factory = lambda b: b.decode('utf8', 'replace')
rn = int(sys.argv[2]) if len(sys.argv) > 2 else d.execute('select max(run_id) from keystone_run').fetchone()[0]
print('build', d.execute('select build from run where run_id=?', (rn,)).fetchone()[0])
un = {i: n for i, n in d.execute('select id,name from unit')}
clean = gathers = 0
for k, i, st, rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id', (rn,)).fetchall():
    M = {g: (n, SP.get(s, s)) for g, n, s in d.execute('select guid,name,spec from keystone_member where keystone_run=?', (k,))}
    last = d.execute('select max(t) from member_sample where run_id=? and instance_id=?', (rn, i)).fetchone()[0] or st
    cc = d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=?', (rn, i)).fetchall()
    first = [(u, e) for u, b, e in cc if b < st + 60000]
    end = max((e or last for u, e in first), default=0)
    spirit = min(((e or last) for u, e in first if un.get(u) == 'Spirit of Hunger'), default=0)
    dead = d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t", (rn, i)).fetchall()
    inside = [x for x in dead if x[0] <= end]
    wipe = len({x[1] for x in inside}) >= 5
    gathers += 1; clean += not inside
    print(f"\n{rt} {M and sorted(n for n, _ in M.values())[0]} played {(last-st)/1000:.0f} s: first gather {len(first)} creatures dead at {(end-st)/1000:.1f} s, Spirit {(spirit-st)/1000:.1f} s, {'WIPE' if wipe else str(len(inside)) + ' deaths in it'}, {len(dead)} deaths in all")
    for t, g, p in dead:
        p = json.loads(p); r = p.get('ready') or {}
        hp = [round(100 * h / m) if m else 0 for h, m in d.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t', (rn, g, t - 6000, t))]
        print(f"   {(t-st)/1000:6.1f} {M.get(g, (g, ''))} by {p.get('killer_name')} hp {hp[::2]} own ready {[x[0] for x in (r.get('own') or []) if not x[1]]} standing {[x[0] for x in (r.get('own') or []) if x[2]]} externals ready {[x[1] for x in (r.get('externals') or []) if not x[2]]}")
print(f'\nkeys {gathers}, no death in the first gather {clean}')
