"""ex.py DB RUN OUT.pkl [SUFFIX_FILTER]: every party's rows with payload from key start; {suffix: dict(key,members{guid:name},rows[(t,guid,feature.type,x,y,payload)])}"""
import sqlite3,sys,json,pickle,collections as C
db,run,out=sys.argv[1],int(sys.argv[2]),sys.argv[3]; pre=sys.argv[4] if len(sys.argv)>4 else ''
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); n=dict(c.execute("select guid,name from bot"))
SP={'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
FULL={'Viad':'Viadok','Kuko':'Kukokarn','Tufl':'Tuflashor','Tret':'Tretrarreis','Saed':'Saedraglia'}
def suf(x):
    f=FULL.get(x[:4]); return x[len(f):] if f and x.startswith(f) else (x[-2:] if f else None)
SKIP={'steer.leg','plan.planned','startup.dungeon_guide_key','selection.refused','loot.looted'}
P={}
for g,x in n.items():
    s=suf(n[g-1]) if x[:4]=='Tret' and n.get(g-1,'')[:4]=='Tufl' else suf(x)
    if s is None: continue
    if s=='' : s='_'
    if not s.startswith(pre) : continue
    P.setdefault(s,dict(members={},rows=[],key=None))['members'][g]=SP[x[:4]]
own={g:s for s,p in P.items() for g in p['members']}
gs=','.join(map(str,own))
for t,g,f,ty,x,y,p in c.execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({gs}) order by t,id",(run,)):
    k=f+'.'+ty
    if k in SKIP: continue
    q=P[own[g]]; d=json.loads(p)
    if k=='run.keystone' and d.get('result')=='running' and not q['key']: q['key']=t
    q['rows'].append((t,g,k,x,y,d))
for s in list(P):
    q=P[s]
    if not q['key']: del P[s]; continue
    q['rows']=[((t-q['key'])/1000,g,k,x,y,d) for t,g,k,x,y,d in q['rows'] if t>=q['key']-30000]
    print(s,q['members'],len(q['rows']),q['rows'][-1][0])
pickle.dump(P,open(out,'wb'),protocol=5)
