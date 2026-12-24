from common import *
S={12195022:(4254,-5638),12195031:(4278,-5613),12195041:(4313,-5602)}
# each log's Matriarchs hit from 15 s before the snow to 120 s after: spawn nearest the first position, first hit and last hit from the snow's start
for r in REFS:
    R=ref(r); lo,sn,hi,dd=refwin(R); A,_=R.master(); ent=lambda i:A.get(i,{}).get('gameID'); F={}
    for e in dd:
        t=R.fs(e['timestamp'])
        if ent(e.get('targetID')) in(241808,241809) and lo<t<hi:
            k=(e['targetID'],e.get('targetInstance',0)); F.setdefault(k,[t,t,ent(k[0])]); F[k][1]=t
    out=[]
    for k,(a,b,e) in sorted(F.items(),key=lambda z:z[1][0]):
        if e!=241808 or a<sn-15 : continue
        p=R.near(f'{k[0]}.{k[1]}',a,4) or R.near(f'{R.by_role("tank")[0]}.0',a,3); q=(p[2],-p[1]) if p else None
        n=min(S,key=lambda s:(S[s][0]-q[0])**2+(S[s][1]-q[1])**2) if q else None
        out.append((n,q and tuple(round(x) for x in q),'+%.0f to +%.0f'%(a-sn,b-sn)))
    print(r,'keys',out)
