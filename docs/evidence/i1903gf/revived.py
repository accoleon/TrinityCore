import sqlite3,json,sys,collections
DB,R=sys.argv[1],int(sys.argv[2]); W=sys.argv[3:]
c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
E=[]
for t,g,f,ty,p,x,y,z in c.execute("select t,guid,feature,type,payload,x,y,z from event where run_id=? and ((feature='death') or (feature='recovery' and type in ('call','start','resume','wipe_hold','wipe_hold_end','point')) or (feature='wipe')) order by t",(R,)):
    E.append((t,n.get(g,'?'),f+'.'+ty,json.loads(p),x,y,z))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running': K.setdefault(n[g][-2:],t)
last={}; tot=collections.Counter(); soon=collections.Counter()
for e in E:
    s=e[1][-2:]
    if s not in K or e[0]<K[s]: continue
    if e[2]=='death.revived': last[e[1]]=e
    if e[2]=='death.died':
        tot[s]+=1; r=last.get(e[1])
        if r and e[0]-r[0]<=15000:
            soon[s]+=1; print(s,round((e[0]-K[s])/1000),e[1][:4],'dies',round((e[0]-r[0])/1000,1),'s after',r[3].get('how') or r[3].get('via') or str(r[3])[:90],'at',(round(r[4] or 0),round(r[5] or 0)),'died',(round(e[4] or 0),round(e[5] or 0)),e[3].get('killer_name'),e[3].get('killer_entry'))
print(sum(soon.values()),dict(soon))
if W:
    s,a,b=W[0],int(W[1]),int(W[2])
    for e in E:
        if e[1][-2:]==s and a<=(e[0]-K[s])/1000<=b: print(round((e[0]-K[s])/1000,1),e[1][:4],e[2],(round(e[4] or 0),round(e[5] or 0)),{k:v for k,v in e[3].items() if k not in('group','instance_id')} if 'point' in e[2] or 'call' in e[2] else str(e[3])[:200])
