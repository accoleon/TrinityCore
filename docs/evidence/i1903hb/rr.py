"""reference party members' paths and casts round the first gather"""
import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
x=sys.argv[1]
r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x);pos=r.positions()
sel=sys.argv[2] if len(sys.argv)>2 else ''
hi=int(sys.argv[3]) if len(sys.argv)>3 else 22
for p,i in pl.items():
    if sel and sel not in i['spec']: continue
    print('==',i['spec'])
    P=[(a[0]-r.fs(t0),a[2],-a[1],a[4]/max(1,a[5])) for a in pos.get(f'{p}.0',[])]
    for s in range(-12,hi):
        q=[a for a in P if s<=a[0]<s+1]
        c=[(ab.get(e['abilityGameID']),act.get(e.get('targetID'),{}).get('name','')[:14]+str(e.get('targetInstance','')) ) for e in ca if e['sourceID']==p and s<=(e['timestamp']-t0)/1000<s+1 and e['type']=='cast' and e['abilityGameID']!=1]
        if q or c: print('%3d'%s,'(%.0f,%.0f) hp%.0f'%(q[-1][1],q[-1][2],100*q[-1][3]) if q else '-',' '.join('%s>%s'%z for z in c))
