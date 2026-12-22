from common import *
W=sys.argv[3].split(',')
for P in parties():
    if P['s'] not in W: continue
    e=[e for e in P['enc'] if 'Hoard' in e[0]][0]; T=e[1]; pn=P['inst']
    print('==',P['s'])
    lo,hi=P['t0']+(T+94)*1000,P['t0']+(T+101)*1000
    for t,p in c.execute(f"select t,payload from event where run_id=? and feature='timeline' and type in('entry','deadly','enemy_cast_begin','enemy_cast') and t between ? and ? order by t",(R,lo,hi)):
        d=json.loads(p)
        if d.get('caster_entry')==241812 or d.get('member','')[-2:]==P['s'] or d.get('party')==pn:
            print(f"  {(t-P['t0'])/1000-T:6.1f} {p[:900]}")
