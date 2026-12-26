# Yards each member walks backwards (away from the tank, against the gather's way south) between 16 and 22 s; the secure stops; the way back to the stand.
from track import *
tot=[];sec=[];ret=[]
for n,(inst,st,m) in enumerate(K,1):
    P={a:[(t,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,st+16000,st+22000))] for a,g in m.items()}
    b={}
    for a,q in P.items():
        if a=='Brew': continue
        b[a]=round(sum(math.dist(u[1:],v[1:]) for u,v in zip(q,q[1:]) if v[2]>u[2]+0.5))
    tot.append(sum(b.values()))
    w=[json.loads(p) for p, in d.execute("select payload from event_row where run_id=? and instance_id=? and type='chain' and payload like '%\"result\":\"regroup\"%'",(rn,inst))]
    ret.append(w[0].get('walk_yd',0) if w else 0)
    print(n,'walked back 16-22 s',b,'way back to the stand %.0f yd'%ret[-1])
print('sum per key median',S.median(tot),'way back median %.0f'%S.median(ret))
