import sqlite3,json,sys,collections
db=sqlite3.connect(sys.argv[1]); t0=1796000363878
cur=db.cursor()
names={g:(n,c) for g,n,c in cur.execute("select guid,name,class from bot")}
G1=['Party-0-00000000000%d'%i for i in range(4,9)]
party={};ent={};kill={}
for g,p,t in cur.execute("select guid,payload,t from event where run_id=3 and type='enter'"):
    j=json.loads(p)
    if j['group'] not in G1: continue
    if j['what']=='member': party[g]=j['group']
    if j['what']=='entrance': ent[j['group']]=t
for p,t in cur.execute("select payload,t from event where run_id=3 and type='kill' and json_extract(payload,'$.entry')=46964"):
    j=json.loads(p)
    if j['group'] in G1: kill[j['group']]=t
spec={}
for g,p in cur.execute("select guid,payload from event where feature='spec' and payload like '%\"to_name\"%'"):
    spec[g]=json.loads(p)['to_name']
tot=collections.Counter();pet=collections.Counter();ms=collections.Counter()
for g,t,p in cur.execute("select guid,t,payload from event where run_id=3 and type='done' and feature='damage'"):
    if g not in party or t>kill[party[g]]: continue
    j=json.loads(p);tot[g]+=j['amount']
    if j.get('source'): pet[g]+=j['amount']
for g,t,p in cur.execute("select guid,t,payload from event where run_id=3 and type='fight_end'"):
    if g not in party or t>kill[party[g]]: continue
    ms[g]+=json.loads(p)['ms']
print("party name class spec total pet in_combat_ms dmg_per_s")
bys=collections.defaultdict(lambda:[0,0,0])
for g in sorted(party,key=lambda g:(party[g],names[g][1])):
    n,c=names[g];s=spec.get(g,'?')
    print(party[g][-2:],n,c,s,tot[g],pet[g],ms[g],round(tot[g]/(ms[g]/1000)))
    if c==3:
        b=bys[s];b[0]+=tot[g];b[1]+=ms[g];b[2]+=1
for s,b in bys.items(): print("pooled",s,b[2],"bots",round(b[0]/(b[1]/1000)))
print("godfrey min from entry:",sorted(round((kill[k]-ent[k])/60000,1) for k in kill))
