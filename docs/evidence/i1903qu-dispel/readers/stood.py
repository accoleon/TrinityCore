#!/usr/bin/env python3
"""stood.py AURA DB:RUN ... | stood.py AURA --logs LOGS.json - why an aura stood longer than 4 s: at its start and at 4 s, the healer's cure (its last cure
less than 8 s ago), the healer dead, targeting barred or no order. In the logs only the cure's recovery is read."""
import collections, json, sqlite3, sys
AURA = int(sys.argv[1]); CURES = (527, 4987, 77130, 88423, 115450, 360823); RECOVERY = 8.0
C = collections.Counter(); n = 0
if sys.argv[2] == '--logs':
    for run, r in json.load(open(sys.argv[3])).items():
        if r['level'] != 20: continue
        T = lambda e: (e['timestamp']-r['t0'])/1000
        pd = r['meta']['playerDetails']; pd = pd.get('data', pd); pd = pd.get('playerDetails', pd)
        who = {p['id'] for L in pd.values() for p in L}; healer = {p['id'] for p in pd['healers']}
        cure = [T(e) for e in r['casts'] if e['sourceID'] in healer and e['type'] == 'cast' and e['abilityGameID'] in CURES]; op = {}
        for e in sorted(r['debuffs'], key=T):
            if e['abilityGameID'] != AURA or e['targetID'] not in who: continue
            k = e['targetID'], e.get('sourceID'), e.get('sourceInstance', 1)
            if e['type'] == 'applydebuff': op[k] = T(e)
            elif e['type'] == 'removedebuff' and k in op:
                a = op.pop(k); n += 1
                if T(e)-a > 4: C['cure recovering' if any(a+4-RECOVERY < x <= a+4 for x in cure if x < T(e)-.3) else 'cure ready'] += 1
else:
    for arg in sys.argv[2:]:
        p, run = arg.rsplit(':', 1); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
        for ks, i, s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?', (run,)).fetchall():
            h = c.execute("select guid from keystone_member where keystone_run=? and role='healer'", (ks,)).fetchone()[0]
            A = {}; cure = []
            for t, g, ty, pl in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and ((feature='dispel' and type in ('applied','ended')) or type='order' and payload like '%\"kind\":\"dispel\"%') order by id", (run, i)):
                d = json.loads(pl)
                if ty == 'applied' and d['aura'] == AURA: A[d['app']] = [t, None, d['target'], d['why'] if 'why' in d else None]
                elif ty == 'ended' and d['app'] in A: A[d['app']][1:2] = [t]; A[d['app']][3] = d['why']
                elif ty == 'order' and d['state'] == 'fired' and d['spell'] in CURES and g == h: cure.append(t)
            for a, e, b, w in A.values():
                if not e: continue
                n += 1
                if e-a <= 4000: continue
                hp = c.execute('select hp from member_sample where guid=? and t<=? order by t desc limit 1', (h, a+4000)).fetchone()
                bar = c.execute("select 1 from event_row where run_id=? and instance_id=? and t between ? and ? and (payload like '%\"reason\":\"interference\"%' or payload like '%\"what\":\"crossing\"%') limit 1", (run, i, a, e)).fetchone()
                k = 'healer dead' if not hp or not hp[0] else 'cure recovering' if any(a+4000-RECOVERY*1000 < x <= a+4000 for x in cure if x < e-300) else 'barred' if bar else 'other'
                C[k] += 1
                if k in ('other', 'barred'): print(f'   i{i} {(a-s)/1000:.1f} s on {b} stood {(e-a)/1000:.1f} s, {w}: {k}')
print(f'{n} auras, over 4 s {sum(C.values())}: {dict(C)}')
