import sys,math,collections,pickle
from logs import load
runs='22980036 23320902 23351536 24460440 24953478 26019547 26582959 26968381 26976463 27177711'.split()
summ=collections.Counter()
for r in runs:
    o=load(r); act,pl=o['act'],o['pl']; e=o['e']
    B=[i for i,a in act.items() if a.get('name')=='Sentinel of Winter']; C=[i for i,a in act.items() if a.get('name')=='Fractured Shivercore']
    nm=lambda i: pl[i]['spec'] if i in pl else act.get(i,{}).get('name',i)
    def at(a,t,tol=2.5):
        v=[x for x in o['pos'].get(a,[]) if abs(x[0]-t)<=tol]; return min(v,key=lambda x:abs(x[0]-t))[1:3] if v else None
    d=lambda a,b: round(math.hypot(a[0]-b[0],a[1]-b[1]),1) if a and b else None
    storm=[x['s'] for x in e if x.get('abilityGameID')==1235656 and x['type']=='cast' and x.get('sourceID') in B]
    begins=[x['s'] for x in e if x.get('abilityGameID')==1235656 and x['type']=='begincast' and x.get('sourceID') in B]
    ends=[]
    for s in storm:
        t=[x['s'] for x in e if x.get('abilityGameID')==1235658 and s-0.5<=x['s']<=s+15]; ends.append(max(t) if t else s)
    drift=[x for x in e if x.get('abilityGameID')==1234314 and x['type'] in('cast',)]
    boss=(B[0],0); 
    alle=[x['s'] for x in e if x.get('sourceID') in B]
    print('==',r,[p['spec'] for p in pl.values()],'fight %.1f-%.1f'%(min(alle),max(alle)),'storm begin/cast/lasttick',[(round(b,1),round(s,1),round(t,1)) for b,s,t in zip(begins,storm,ends)])
    hits=[x for x in e if x['type']=='damage' and x.get('abilityGameID') in(1263590,1263597)]
    for x in drift:
        t=x['s']; h=[y for y in hits if t+5.4<=y['s']<=t+6.8]; rel=[round(t-b,1) for b in begins if -20<=t-b<=20]
        who=[(nm(y['targetID']).split('-')[-1],d(at((y['targetID'],0),y['s']),at(boss,y['s'],8)),y['amount']+y.get('absorbed',0)>>10) for y in h if y['abilityGameID']==1263590]
        det=[nm(y['targetID']).split('-')[-1] for y in h if y['abilityGameID']==1263597]
        other=[round(b-t,1) for b in begins if b>t][:1]
        st='none'
        for b,s,l in zip(begins,storm,ends):
            if b<=t+6<=l+8: st='begin%+.1f end%+.1f'%(t+6-b,t+6-l)
        out='SOAK' if who else 'DETON' if det else 'NOTHING'
        summ[(('storm' if st!='none' else 'free'),out,len(who))]+=1
        print('   drift %.1f circle end vs storm: %s -> %s %s %s'%(t,st,out,who,det))
    for y in hits:
        if not any(5.4<=y['s']-x['s']<=6.8 for x in drift): print('   hit without drift',round(y['s'],1),y['abilityGameID'],nm(y['targetID']))
print(summ)
