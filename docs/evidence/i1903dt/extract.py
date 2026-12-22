# per +24 decision: per member per second damage by source entry (health_removed), effective heal (self / other), hp
import sys,json,sqlite3,pickle
from load import *
db,runs=sys.argv[1],tuple(int(x) for x in sys.argv[2].split(','))
P=load(((db,runs),))
c=sqlite3.connect(f"file:{db}.sqlite?mode=ro",uri=True)
name={n:g for g,n in c.execute("select guid,name from bot")}
out=[]
for k,v in P.items():
    dec={}; mem=set(); first=None
    for t,p in v['rows']:
        if p.get('result')=='decide':
            dec[p['seq']]=(t,p); mem|={m.split(':')[0] for m in p['members'].split()}
    for t,p in v['rows']:
        if p.get('result')=='outcome' and p['seq'] in dec:
            t0=t-int(p['fight_s']*1000)
            fight=dict(key=k,party=v['holder'],tkey=(t0-v['start'])/1000,d=dec[p['seq']][1],o=p,dmg=collections.defaultdict(float),heal=collections.defaultdict(float),maxhp={},deaths=[])
            for n in mem:
                g=name.get(n)
                if g is None: continue
                for tt,pl in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(g,t0,t+1500)):
                    q=json.loads(pl); s=(tt-t0)//1000
                    fight['maxhp'][n]=q.get('max_hp',0)
                    fight['dmg'][(n,q['source_entry'],q['spell'],s)]+=q['health_removed']
                    if q.get('killed'): fight['deaths'].append((n,s,q['source_entry'],q['spell']))
                for tt,pl in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='heal' and type='done'",(g,t0,t+1500)):
                    q=json.loads(pl); tg=q['target']
                    if q['effective'] and tg in mem: fight['heal'][(tg,n==tg,(tt-t0)//1000)]+=q['effective']
            fight['dmg']=dict(fight['dmg']); fight['heal']=dict(fight['heal']); out.append(fight)
pickle.dump(out,open(f'f_{db}.pkl','wb')); print(db,len(out))
