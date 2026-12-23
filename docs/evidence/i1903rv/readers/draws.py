"""draws.py: the draw a gather was projected with beside the draw it had, by its number of packs"""
import json,sqlite3,collections as C,statistics as st
A=C.defaultdict(list)
for tag in('rg','qz'):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True); op={}
    for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='capacity' order by t"):
        p=json.loads(p); i=p.get('instance_id')
        if p['result']=='decide': op[i]=p
        elif p['result']=='outcome' and i in op:
            d=op.pop(i)
            if p.get('draw_s',-1)>=0 and not d['beside']: A[min(len(d['route_pulls'].split(',')),7)].append((d['proj_draw_s'],p['draw_s'],d['route_pulls'],p['fight_s'],d['proj_kill_s'],p['outcome'],d['key_level'],d['chosen']))
for n in sorted(A):
    v=A[n]; print(n,'packs',len(v),'projected median %.1f'%st.median(x[0] for x in v),'drawn median %.1f mean %.1f'%(st.median(x[1] for x in v),st.mean(x[1] for x in v)),'| kill seconds from the first blow over projected, by level',{l:'%.2f (%d)'%(sum(x[3] for x in v if x[6]==l and x[5]=='kill')/max(1,sum(x[4] for x in v if x[6]==l and x[5]=='kill')),sum(1 for x in v if x[6]==l)) for l in(20,24)})
for x in A[2]: print(x)
