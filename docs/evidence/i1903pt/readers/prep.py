import sqlite3,json,pickle,collections as C,bisect,sys
sys.path[:0]=['/tmp/pn']
from lib import *
G=db.execute
out={}
inst=dict(zip(['aa','ab','ac','ad'],[1,2,3,4]))
for k,X in D['ours'].items():
    r=k[1]; P={}
    tank=X['DeathKnight-Blood']['g']
    rows=G("select t,payload from event where run_id=3 and guid=? and type='stand_pack' order by t",(tank,)).fetchall()
    P['sp']=[]
    for t,p in rows:
        d=json.loads(p); u=[]
        for z in d['units'].split(';'):
            if z:
                e,x,y,hp,s=z.split(':')[:5]; u.append((int(e),float(x),float(y),float(hp),s))
        far=[f.split(':') for f in d['far'].split(';') if f]
        P['sp'].append((t,d['s'],d['stand'],d['gate'],d['tank_x'],d['tank_y'],d['tank_moving'],u,d['chain'],far,d['instance_id'],d['fighting'],d['on_tank']))
    P['inst']=P['sp'][0][10] if P['sp'] else 0
    P['m']={}
    for s,q in X.items():
        g=q['g']; B=base(X,s)*1000
        o=[(t,json.loads(p)) for t,p in G("select t,payload from event where run_id=3 and guid=? and feature='controller' and type='order' order by t",(g,)) if '"kind":"target"' in p]
        a=[(t,json.loads(p)) for t,p in G("select t,payload from event where run_id=3 and guid=? and feature='target' and type='assist' order by t",(g,))]
        cl=[(t,ty,json.loads(p)) for t,ty,p in G("select t,type,payload from event where run_id=3 and guid=? and feature='owner' and type in('claim','release') order by t",(g,))]
        pos=G("select t,x,y from event where run_id=3 and guid=? and map=2825 and x is not null order by t",(g,)).fetchall()
        ki=[(t,json.loads(p)) for t,p in G("select t,payload from event where run_id=3 and guid=? and type in('interrupt') order by t",(g,))]
        P['m'][s]=dict(g=g,B=B,o=o,a=a,cl=cl,pos=pos,ki=ki)
    P['chain']=[(t,json.loads(p)) for t,p in G("select t,payload from event where run_id=3 and guid in (%s) and feature='pull' and type='chain' order by t"%','.join(str(q['g']) for q in X.values()))]
    out[r]=P
    print(r,P['inst'],len(P['sp']),{s:(len(m['o']),len(m['pos'])) for s,m in P['m'].items()})
ec=C.defaultdict(list)
for t,ty,p in G("select t,type,payload from event where run_id=3 and type in('enemy_cast_begin','enemy_cast','interrupt_outcome')"):
    ec[ty].append((t,json.loads(p)))
pickle.dump(dict(p=out,ec=dict(ec)),open('/tmp/pt/prep.pkl','wb'))
