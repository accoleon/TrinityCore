import pickle,json,collections,sqlite3
r=pickle.load(open('refev.pkl','rb'))
nm={s:n for s,n in sqlite3.connect('dbc.sqlite').execute('select ID,Name from SpellName')}
ev={}
for q,es in r:
    if 'dataType:All' in q or 'dataType: All' in q:
        for e in es:
            if e.get('sourceID')==8 or e.get('targetID')==8: ev[json.dumps(e,sort_keys=True)]=e
ev=sorted(ev.values(),key=lambda e:e['timestamp'])
print(collections.Counter(e['type'] for e in ev).most_common(12))
rc=collections.Counter(); amt=collections.Counter(); w=collections.Counter()
for e in ev:
    if e['type'] in('resourcechange','energize') and e.get('resourceChangeType')==9:
        k=nm.get(e['abilityGameID']),e['abilityGameID']; rc[k]+=1; amt[k]+=e['resourceChange']; w[k]+=e.get('waste',0)
print([(k,rc[k],amt[k],w[k]) for k in rc])
hp=collections.defaultdict(collections.Counter)
last=None; per=collections.defaultdict(list)
C=[e for e in ev if e['type']=='cast' and e['sourceID']==8 and 'classResources' in e]
print(json.dumps(C[5])[:800])
for e in C:
    for x in e['classResources']:
        if x['type']==9: hp[nm.get(e['abilityGameID'])][(x['amount'],x.get('cost'))]+=1
for k in ('Holy Shock','Shield of the Righteous','Word of Glory','Flash of Light','Holy Light','Judgment','Hammer of Wrath','Holy Bulwark','Sacred Weapon'): print(k,hp[k].most_common(10))
# auras of note on self
a=collections.Counter((nm.get(e['abilityGameID']),e['abilityGameID']) for e in ev if e['type'] in('applybuff','refreshbuff') and e['targetID']==8 and e['sourceID']==8)
print(a.most_common(45))
print('=====')
P=collections.Counter()
for i,e in enumerate(ev):
    if e['type']=='resourcechange' and e['abilityGameID']==138248:
        near=set((nm.get(x['abilityGameID']),x['type']) for x in ev[max(0,i-40):i+20] if abs(x['timestamp']-e['timestamp'])<=30 and x['type'] in('cast','applybuff','refreshbuff','heal','resourcechange') and x.get('sourceID')==8)
        P.update(near)
print(P.most_common(14))
S=[e for e in ev if e.get('abilityGameID') in(157128,157131)]
print(collections.Counter((e['type'],e['abilityGameID'],e['targetID']) for e in S))
t=collections.defaultdict(list)
for e in S:
    if e['type']=='applybuff' and e['abilityGameID']==157128: t[e['targetID']].append((e['timestamp'],e.get('absorb')))
for k,v in t.items(): print(k,[round((b[0]-a[0])/1000,1) for a,b in zip(v,v[1:])][:40],[x[1] for x in v][:12])
print([json.dumps(e) for e in S if e['type']!='damage'][:3])
B=[e for e in ev if nm.get(e.get('abilityGameID'),'').startswith('Beacon') and e['type'] in('applybuff','removebuff')]
print(collections.Counter((e['abilityGameID'],e['type'],e['targetID']) for e in B))
