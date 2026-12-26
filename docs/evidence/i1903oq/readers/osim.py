import sys; sys.path.insert(0,'/tmp/oq')
from sim import *
import random
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
STUNS={119381:3,30283:3,46968:2,179057:2,192058:3}
CAST={}
for db in('om','ol','oj'):
    d=sqlite3.connect(f'file:{J}{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        CAST[db,inst]=sorted(((t-st)/1000,json.loads(p)['spell']) for g in O[db,inst]['M'] for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and t>? and type in('cast_verified','cast_unverified')",(run,g,st)) if json.loads(p).get('spell') in STUNS)
def ourstuns(tags=('om','ol','oj')):
    for k,v in O.items():
        if k[0] not in tags: continue
        X=[(x[0],x[1]) for x in v['sw'] if x[3]==v['tk']]
        K=[(t+(2 if s==192058 else 0),STUNS[s]) for t,s in CAST[k]]
        for i,(t,dur) in enumerate(K):
            who={x[1] for x in X if t-2.5<=x[0]<t}
            if len(who)<6: continue
            Y=[x[0] for x in X if x[1] in who and t+1<=x[0]<t+dur+3]
            if not Y or sum(t+.5<x[0]<t+dur-.7 for x in X if x[1] in who)>2: continue
            e=Y[0]; nx=min([q[0] for q in K[i+1:] if q[0]>e]+[1e12]); sw=C.defaultdict(list)
            for x in X:
                if x[1] in who and e-.01<=x[0]<e+24: sw[x[1]].append(x[0])
            yield k,v,t,e-.01,who,nx,sw
def tracks(v,s,t):
    P=v['cpos'].get(s,[]); T=v.setdefault('_T',{}).setdefault(s,[z[0] for z in P]); pt=v['_T'].setdefault('tk',[z[0] for z in v['pos']])
    a,b=at(v['pos'],pt,t),at(P,T,t); return math.dist(a,b) if a and b else None
def replay(v,q,retry,nx):
    """q: the measured swings. A late swing's wait is a block; it is asked again every `retry` s."""
    blocks=[]
    for a,b in zip(q,q[1:]):
        if b-a>2.06: blocks.append((a+1.99,b-.005))
    t=q[0]; r=[t]; end=q[-1]
    while t<end:
        t+=2.005
        while any(a<=t<b for a,b in blocks): t+=retry
        r.append(t)
    return r
if __name__=='__main__':
    P=C.defaultdict(list); lag=C.defaultdict(list); n=0
    for k,v,t,e,who,nx,sw in ourstuns():
        p=profile(sw,e,nx)
        if p[0] is None or p[0]<.9: continue
        P['ours measured'].append(p); P['ours '+k[0]].append(p)
        for rt in(.1,.5): P[f'replay, retry {rt}'].append(profile({s:replay(v,q,rt,nx) for s,q in sw.items()},e,nx))
        n+=1
        if n in(2,5,9,14,20,26):
            print('##',k,v['route'],'stun',round(t,1),'end',round(e,1),'next',round(nx-e,1),[x and round(x,2) for x in p])
            for s,q in sorted(sw.items(),key=lambda z:z[1][0]): print('   ',s,'first',round(q[0]-e,2),'steps',[round(b-a,2) for a,b in zip(q,q[1:]) if a<e+14],'yd due',[round(tracks(v,s,a+2) or -1,1) for a in q[:-1] if a<e+14])
    for a,b in P.items(): show(a,b)
