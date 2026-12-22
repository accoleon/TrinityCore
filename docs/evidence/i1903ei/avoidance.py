import sqlite3,json,collections
S='/home/accoleon/wowmidnight-runtime/evidence/i1903ei/scratch/'
for db in('df','dg','dj'):
    c=sqlite3.connect(f'file:{S}{db}.sqlite?mode=ro',uri=True); o=collections.Counter(); fr=collections.Counter(); dp=[];pp=[]
    for (p,) in c.execute("select payload from event where type='taken' and guid in(select guid from bot where class=10) and payload like '%\"kind\":\"melee\"%'"):
        x=json.loads(p); o[x['outcome']]+=1; fr[(x['front'],x['cast_no_defense'])]+=1; dp.append(min(x['dodge_pct'],100)); pp.append(x['parry_pct'])
        o['front:'+x['outcome'] if x['front'] else 'behind:'+x['outcome']]+=1
    n=sum(v for k,v in o.items() if ':' not in k); print(db,n,{k:round(100*v/n,1) for k,v in sorted(o.items())},{k:round(100*v/n,1) for k,v in fr.items()},'mean dodge chance',round(sum(dp)/n,1),'parry',round(sum(pp)/n,1))
H=json.load(open(S+'hits-Rq8vjW6TXLaMwYPA.json')) if 0 else None
o=json.load(open(S+'ref-Rq8vjW6TXLaMwYPA.json')); T=o['tank'][0]
c=collections.Counter(d['hitType'] for d in o['dt'] if d['abilityGameID']==1); n=sum(c.values()); print('ref',n,{k:round(100*v/n,1) for k,v in c.items()})
# avoidance by known attack from front? shares by creature
g=collections.defaultdict(collections.Counter)
for d in o['dt']:
    if d['abilityGameID']==1: g[o['ac'][str(d['sourceID'])]['name']][d['hitType']]+=1
for k,v in g.items(): m=sum(v.values()); print(k,m,{a:round(100*b/m,1) for a,b in sorted(v.items())})
