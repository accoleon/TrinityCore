import sys; sys.path.insert(0,'/tmp/rb/docs/evidence/i1903qy/readers'); sys.path.insert(0,'/tmp/qw/x/r'); sys.argv=['x','/tmp/rb/w/ref21chk.json']
import ref, ref21, math
for name in('22980036','nMqTCFLx9XH31vG6#14'):
    m,_=ref21.fight() if name=='22980036' else (None,None)
    r=_ if name=='22980036' else ref21._r()[1]
    A,_x=r.master(); pos=r.positions(); b=[k for k in pos if A.get(int(k.split('.')[0]),{}).get('gameID')==246404]; q=[k for k in pos if A.get(int(k.split('.')[0]),{}).get('gameID')==245145]
    ev=[r.fs(e['timestamp']) for e in r.events('DamageDone') if e['type']=='damage' and A.get(e.get('targetID'),{}).get('gameID')==246404]; a=min(ev)
    print(name,'boss at',a,b,[ (round(v[0]-a),round(v[2]),round(-v[1])) for v in pos[b[0]]][:12] if b else '')
    for k in q:
        v=[x for x in pos[k] if -40<=x[0]-a<=120]
        if v: print('  ',k,[(round(x[0]-a),round(x[2]),round(-x[1])) for x in v][::max(1,len(v)//18)])
