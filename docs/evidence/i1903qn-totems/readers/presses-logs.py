# logged Nanea fights: health the flames strike, damage share of max, what healers and members press in the 10 s after the summon against the rest of the fight
import pickle,collections as C,statistics as S,os,sys
os.chdir('/tmp/qe'); sys.path.insert(0,'/tmp/qe')
P=C.defaultdict(lambda:[0,0]);dm=[];low=[];cad=[];fight=[]
W=B=0.0
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'log-{x}.pkl','rb')); act=d['act'];pl=d['pl'];T=d['T'];z=d['zero'];ab=d['ab'];ts=lambda e:(e['timestamp']-z)/1000
    ids={i for i,a in act.items() if a.get('gameID')==272074}; na={i for i,a in act.items() if a.get('gameID')==244889}
    nn=[ts(e) for e in T['DamageDone','Friendlies'] if e.get('targetID') in na and e.get('amount',0)>0]
    if not nn: print(x,'no hits'); continue
    a,b=min(nn),max(nn); fl=[e for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931]
    casts=sorted(ts(e) for e in T['Casts','Enemies'] if e.get('abilityGameID')==1309925 and e['type']=='cast'); fight.append(b-a)
    print(x,'fight %.0f s'%(b-a),'summons at',[round(c-a,1) for c in casts],'strikes',len(fl),'deaths',sum(a<=ts(e)<=b for e in T['Deaths','Friendlies']))
    tick=C.defaultdict(list)
    for e in fl:
        if e.get('maxHitPoints'): dm.append(100*(e.get('unmitigatedAmount') or 0)/e['maxHitPoints']); low.append(100*e['hitPoints']/e['maxHitPoints'])
        tick[e['sourceID'],e.get('sourceInstance',0),e['targetID']].append(ts(e))
    for v in tick.values(): cad+=[round(q-p,1) for p,q in zip(v,v[1:]) if q-p>.2]
    inw=lambda t:any(c<=t<=c+9 for c in casts)
    w=sum(min(c+9,b)-c for c in casts if c<b); W+=w; B+=b-a-w
    for e in T['Casts','Friendlies']:
        t=ts(e)
        if e['type']=='cast' and a<=t<=b and e['sourceID'] in pl:
            p=pl[e['sourceID']]; sp=getattr(p,'spec',None) or (p.get('spec') if isinstance(p,dict) else p); n=ab.get(e['abilityGameID']); n=n.get('name') if isinstance(n,dict) else n
            P[str(sp),str(n)][0 if inw(t) else 1]+=1
print('raw % of max',S.median(dm),'health at strike q10',sorted(low)[len(low)//10],'cadence',C.Counter(cad).most_common(5),'fight',sorted(round(f) for f in fight)); print('window s',W,'rest s',B)
R=[(k,n,m,(n/W)/((m+.5)/B)) for k,(n,m) in P.items() if n>=5]
for k,n,m,r in sorted(R,key=lambda z:-z[3])[:28]: print(k,'in window',n,'outside',m,'rate ratio %.1f'%r)
