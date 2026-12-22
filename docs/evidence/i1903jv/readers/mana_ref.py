from ref import *
H=3
ca=[e for e in ev("Casts") if e['sourceID']==H and e['s']>=-1 and e.get('classResources')]
cost=collections.defaultdict(list); 
for e in ca:
    if e['type']!='cast': continue
    for r in e['classResources']:
        if r['type']==0: cost[ab.get(e['abilityGameID'])+' %d'%e['abilityGameID']].append(r.get('cost',0) or 0)
tot=0
for k,v in sorted(cost.items(),key=lambda x:-sum(x[1])): 
    tot+=sum(v); print(f"{k:30} n {len(v):3} sum {sum(v):8} costs {collections.Counter(v).most_common(5)}")
m=[(e['s'],r['amount']) for e in ca for r in e['classResources'] if r['type']==0]
print('spent',tot,'start',m[0],'end',m[-1],'gained',tot-(m[0][1]-m[-1][1]),'per s',(tot-(m[0][1]-m[-1][1]))/237.5)
try:
    rs=ev("Resources"); G=collections.Counter(); N=collections.Counter()
    for e in rs:
        if e.get('targetID')==H and e['s']>=0 and e.get('resourceChangeType')==0: G[ab.get(e['abilityGameID'])+' %d'%e['abilityGameID']]+=e['resourceChange']-e.get('waste',0); N[e['abilityGameID']]+=1
    print(G,N)
except BaseException as x: print('res',repr(x)[:300])
j=json.load(open('ref-with-mana.json'))['player_resources']['Shaman-Restoration 1']; print({k:(str(v)[:600]) for k,v in j.items() if k!='samples'})
print([ (round(a-270),b) for a,b in j['samples'] if 268<a<510][::3])
