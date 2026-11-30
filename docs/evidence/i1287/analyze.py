import sqlite3,json,sys,collections
db=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2])
cur=db.cursor()
names={g:(n,c) for g,n,c in cur.execute("select guid,name,class from bot")}
party={};ent={};kill={}
for g,p,t in cur.execute("select guid,payload,t from event where run_id=? and type='enter'",(run,)):
    j=json.loads(p)
    if j['what']=='member': party[g]=j['group']
    if j['what']=='entrance': ent[j['group']]=t
tmax=cur.execute("select max(t) from event where run_id=?",(run,)).fetchone()[0]
for p,t in cur.execute("select payload,t from event where run_id=? and type='kill' and json_extract(payload,'$.entry')=46964",(run,)):
    kill[json.loads(p)['group']]=t
end=lambda g:kill.get(party[g],tmax)
spec={}
for g,p in cur.execute("select guid,payload from event where feature='spec' and payload like '%\"to_name\"%'"):
    spec[g]=json.loads(p)['to_name']
tot=collections.Counter();ms=collections.Counter()
for g,t,p in cur.execute("select guid,t,payload from event where run_id=? and type='done' and feature='damage'",(run,)):
    if g in party and t<=end(g): tot[g]+=json.loads(p)['amount']
for g,t,p in cur.execute("select guid,t,payload from event where run_id=? and type='fight_end'",(run,)):
    if g in party and t<=end(g): ms[g]+=json.loads(p)['ms']
main={}
for g,t,p in cur.execute("select guid,t,payload from event where feature='gear' and type='equipped' order by t"):
    j=json.loads(p)
    if j.get('slot')==15 and g in names and names[g][1]==4: main[g]=(j['item'],j.get('type_key'),j.get('spec'))
rows=[];by=collections.defaultdict(list)
for g in sorted(party,key=lambda g:(party[g],names[g][1])):
    n,c=names[g]
    if c!=4 or not ms[g]: continue
    d=round(tot[g]/(ms[g]/1000));by[spec.get(g,'?')].append(d)
    print(party[g][-2:],n,spec.get(g,'?'),main.get(g),tot[g],ms[g],d)
for s,v in by.items():
    v=sorted(v);print(s,len(v),"median",v[len(v)//2],"worst",v[0])
print("godfrey min:",sorted(round((kill[k]-ent[k])/60000,1) for k in kill))
