# Restless Amani to Restless Amani assist swaps, stand walks to an Amani (ended short, victim distance, how they ended)
# and the ranged stand picks on an Amani by source, in one encounter.
# usage: python3 -I amani_walks.py <bots-events.sqlite> <encounter id>
import sqlite3,json,sys,collections,statistics
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); enc=int(sys.argv[2])
t0,t1=db.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
amani_swap=0; to_amani=0; ends=[]; replaced=collections.Counter(); spots=collections.Counter()
for f,ty,p in db.execute("select feature,type,payload from event where t between ? and ? and ((feature='target' and type='assist') or (feature='spacing' and type='posture'))",(t0,t1)):
    p=json.loads(p)
    if f=='target':
        if p.get('what')=='drop' and p.get('target')=='Restless Amani' and "to 'Restless Amani'" in p.get('reason',''): amani_swap+=1
        if p.get('what')=='attack' and p.get('target')=='Restless Amani': to_amani+=1
    elif p.get('what')=='stand_walk_end' and p.get('target')=='Restless Amani':
        ends.append(p); replaced[(p['replaced'],p['active_type'])]+=1
    elif p.get('what')=='dps_spot' and p.get('victim')=='Restless Amani':
        spots[p.get('from')]+=1
print('amani->amani swaps', amani_swap, 'attack rows on amani', to_amani)
print('stand_walk_end on amani', len(ends), 'short>3yd', sum(1 for e in ends if e['left_yd']>3), 'victim_yd median', round(statistics.median([e['victim_yd'] for e in ends]),1) if ends else None, 'replaced', dict(replaced))
print('dps_spot on amani by from', dict(spots))
