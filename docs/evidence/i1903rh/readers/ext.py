import sqlite3,json,pickle
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
P=pickle.load(open('encs.pkl','rb')); out=[]
R={'qz':2,'qr':2,'qf':2}
SPEC={}
for p in P:
    if p['players'][0]['name'][-2]!='b': continue
    c=sqlite3.connect(f"file:{D}{p['set']}.sqlite?mode=ro&immutable=1",uri=True)
    r=R[p['set']]; e=p['enc']; inst=e['instance_id']
    mem={x['guid']:x['name'] for x in p['players']}
    a,b=e['opened_ms']-420000,e['ended_ms']+3000
    ev=[]
    q=c.execute(f"select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and (guid in ({','.join(map(str,mem))}) or guid is null) order by t,id",(r,a,b))
    names=set(mem.values())
    for t,g,f,ty,pl in q:
        if t<e['opened_ms']-3000 and (f,ty) not in (('rotation','cast_verified'),('controller','order'),('cooldown','cast'),('rotation','defensive_order')): continue
        d=json.loads(pl)
        if g is None:
            if 'instance' in d and d['instance']!=inst: continue
            if 'instance_id' in d and d['instance_id']!=inst: continue
        ev.append(((t-e['opened_ms'])/1000,mem.get(g),f,ty,d))
    out.append(dict(id=f"{p['set']} {p['players'][0]['name'][-2:]}#{e['id']}",enc=e,mem=mem,ev=ev))
    print(out[-1]['id'],e['result'],len(ev))
pickle.dump(out,open('pulls.pkl','wb'))
import collections
C=collections.Counter()
ex={}
for p in out:
    for x in p['ev']:
        C[x[2:4]]+=1; ex.setdefault(x[2:4],x)
for k in (('damage','taken'),('heal','done'),('controller','cooldown_plan'),('controller','defensive_hit'),('controller','external_wait'),('controller','order'),('cooldown','cast'),('timeline','defensive'),('controller','external_plan'),('metrics','aura'),('heal','cast'),('heal','projection'),('heal','raid_damage'),('heal','nothing'),('consumable','none'),('rotation','cast_verified')):
    print(k,C[k],ex.get(k))
