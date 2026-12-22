"""both.py: our gathers and the references' trash before the first boss in one shape -> /tmp/fs/both.pkl
side: set, label, n (seconds), alive[s], loss[s] {tank,others}, casts [(start, land, spell)], cancelled [(s, spell, why)], heals of the healer [(s, target role, spell, eff, over, crit, periodic,
hp fraction before, max)], hp {member: [(s, frac)]}, role {member: t/h/d}, dead [(s, member)], pos/mpos, auras."""
import sys; sys.path.insert(0,'/tmp/fs'); sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fs/tree/docs/evidence/i1903fi')
import open_archives,pickle,json,collections,bisect
L=open_archives.L; mpc=L.mpc
import ours_need as ON
CT={1064,77472,188443,188196,51505,8004,73920}
def ours(k):
    out=[]
    for f,o in zip(pickle.load(open(f'/tmp/fi/g_{k}.pkl','rb')),pickle.load(open(f'/tmp/fs/h_{k}.pkl','rb'))):
        if not o: continue
        n=int(f['o']['fight_s'])+1; al=ON.alive(f['life'],n); role=f['role']; h=o['h']
        lo=[[0,0] for _ in range(n+1)]; hp=collections.defaultdict(list); dead=[]
        for x in f['taken']:
            s=int(x[0]); 
            if 0<=s<=n: lo[s][0 if role[x[1]]=='t' else 1]+=x[4]
            if x[8]: hp[x[1]].append((x[0],x[7]/x[8]))
        for x in f['deaths']: dead.append((x[1],x[0])); hp[x[0]].append((x[1],0.0))
        heals=[];casts=[];canc=[];aur=[];C=[]
        hc=collections.defaultdict(list)
        for s,fe,ty,q in o['ev']:
            if fe=='H':
                sp,tg,amt,eff,ov,cr,per,thp,tm,ab=q
                if tg in role and tm:
                    heals.append((s,tg,sp,eff,ov,cr,per,(thp-eff)/tm,tm)); hp[tg].append((s,thp/tm))
                    if not per: hc[sp].append(s)
            elif fe=='metrics' and q.get('self'): aur.append((s,q['spell'],q['what'],q.get('stacks'),q.get('remaining_ms')))
            elif fe=='rotation':
                w=q.get('why') or ''
                if ty=='cast' and q.get('what')=='face_hold' and q['spell'] in CT: C.append([s,s+q.get('cast_ms',0)/1000,q['spell'],0])
                elif ty=='cast' and q.get('what')=='face_hold_end' and q['spell'] in CT and C and C[-1][2]==q['spell']:
                    C[-1][1]=s; C[-1][3]=1 if q['outcome']=='landed' else -1
                elif ty in('cast_verified','cast_unverified'):
                    sp=q['spell']
                    if w.startswith(('cancelled','failed')):
                        canc.append((s,sp,w,q.get('cancel_site','')[:40],(q.get('cast_ms',0)-q.get('left_ms',0))/1000,q.get('result')))
                        continue
                    if sp in(188443,188196,51505): continue
                    st=s-q['read_ms']/1000 if 'read_ms' in q else s
                    C.append([st,st,sp,1])
        for c in C:
            if c[3]<0: continue
            if c[2] in(1064,77472,8004):
                v=hc[c[2]]; i=bisect.bisect_left(v,c[0]-.05); c[1]=v[i] if i<len(v) and v[i]-c[0]<3 else c[0]
            casts.append((c[0],max(c[0],c[1]),c[2]))
        for m in hp: hp[m].sort()
        out.append(dict(set=k,run=o['run'],label=k,n=n,alive=al,loss=lo,casts=sorted(casts),canc=canc,heals=heals,hp=dict(hp),role=role,h=h,dead=sorted(dead),pos=o['pos'],mpos=o['mpos'],aur=aur,outcome=f['o']['outcome'],tkey=f['tkey'],mx=max(al)))
    return out
def ref(i,lab):
    r=mpc.resolve_ref(i,mpc.WclCache(L.RT/"cache"/"warcraftlogs")); pl=r.players(); ow=r.owner(); s0=L.ref(i); al=L.alive_at(s0); hi=int(s0.hi)
    role={a:p['role'][0] for a,p in pl.items()}; h=[a for a in role if role[a]=='h'][0]; T=lambda e:r.fs(e['timestamp'])
    n=hi; lo=[[0,0] for _ in range(n+1)]; hp=collections.defaultdict(list)
    for e in r.events('DamageTaken','Friendlies',0,hi):
        if e.get('targetID') in pl:
            lo[min(n,int(T(e)))][0 if role[e['targetID']]=='t' else 1]+=e.get('amount',0)
            if e.get('maxHitPoints') and e.get('resourceActor')==2: hp[e['targetID']].append((T(e),e['hitPoints']/e['maxHitPoints']))
    heals=[]
    if i=='26582959':
        for e in r.events('Healing','Friendlies',0,hi):
            if e['type']=='heal' and e.get('targetID') in pl and ow.get(e.get('sourceID'),e.get('sourceID'))==h:
                m=e.get('maxHitPoints') or 0
                heals.append((T(e),e['targetID'],e['abilityGameID'],e['amount'],e.get('overheal') or 0,e.get('hitType')==2,bool(e.get('tick')),(e['hitPoints']-e['amount'])/m if m else None,m))
                if m: hp[e['targetID']].append((T(e),e['hitPoints']/m))
    casts=[];beg=None
    for e in r.events('Casts','Friendlies',0,hi):
        if e.get('sourceID')!=h: continue
        t=T(e); s=e['abilityGameID']
        if e['type']=='begincast': beg=(t,s)
        elif e['type']=='cast' and s not in mpc.NOT_A_CAST:
            if beg and beg[1]==s and t-beg[0]<4: casts.append((beg[0],t,s)); beg=None
            else: casts.append((t,t,s))
    pos={role[a]+str(a):[(x[0],x[1],x[2]) for x in r.positions().get(f'{a}.0',[])] for a in pl}
    for m in hp: hp[m].sort()
    A=[al[s] if not callable(al) else al(s) for s in range(n+1)]
    return dict(set='ref',run=i,label=lab,n=n,alive=A,loss=lo,casts=sorted(casts),canc=[],heals=heals,hp=dict(hp),role=role,h=h,dead=[],mpos=pos,pos=[(x[0],x[1],x[2],0) for x in r.positions().get(f'{h}.0',[])],aur=[],outcome='ref',tkey=0,mx=max(A))
if __name__=='__main__':
    O=[ref('26582959','+24'),ref('27596246','+25'),ref('27700909','+22')]
    for k in('dn','dj','df','dd','dg'): O+=ours(k); print(k,len(O),flush=True)
    pickle.dump(O,open('/tmp/fs/both.pkl','wb'))
