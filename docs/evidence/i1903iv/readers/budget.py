"""budget.py [DB RUN PICKLE]: every second of each party's key in one block and one class, beside the reference.
Blocks end at the death of a route pull's last creature (Group.pull.kill spawn ids) or a boss's pull and death. A second is `fight` when a creature fights
(first to last contact with the party, contacts more than 8 s apart are two spells) ; otherwise the hold it falls in, first match: wipe (first death of a wiped fight's detection to resume),
dead/top-up (recovery start to resume), regroup (lead.regroup holding), healer (pull.healer_hold), prepull, patrol, offering (a gate.use used later in the same gap),
walk (tank moves 2 yd in the second), stand. Summons (Effigies, tombs, shivercores, totems) are counted apart."""
import collections as C, json, math, pickle, sqlite3, statistics as st, sys
W='/home/accoleon/wowmidnight-runtime/evidence/i1903iv/work'
DB,RUN,PK=(sys.argv[1:4]+[None]*3)[:3] if len(sys.argv)>3 else (W+'/run7.sqlite','5',W+'/pk/r7-5.pkl')
SUM={245567,246591,244759,248666,272074}; HB,SW,NA=241812,244100,246404
BL=['pulls 1-9','pulls 10-12','p12 to Hoardmonger','Hoardmonger','pulls 16-17','pulls 18-20','p20 to Sentinel','Sentinel','after']
BIN=[(1,1),(2,2),(3,4),(5,7),(8,11),(12,99)]
binof=lambda n: next(i for i,(a,b) in enumerate(BIN) if a<=n<=b)
def lives(done,taken):
    ct=C.defaultdict(list); hp=C.Counter(); en={}
    for t,u,e,a in done: ct[u].append(t); hp[u]+=a; en[u]=e
    for t,u,e in taken:
        if u in en: ct[u].append(t)
    out=[]
    for u,v in ct.items():
        v.sort(); a=b=v[0]
        for t in v[1:]:
            if t-b>8: out.append((a,b,u,en[u])); a=t
            b=t
        out.append((a,b,u,en[u]))
    return out,hp,en
def seconds(n,L,hp):
    alive=[0]*(n+2); summ=[0]*(n+2)
    for a,b,u,e in L:
        for s in range(int(a),min(n,int(b))+1): (summ if e in SUM or (hp[u]<3e6 and e not in(241809,)) else alive)[s]+=1
    return alive,summ
def ref():
    R=pickle.load(open(W+'/pk/ref.pkl','rb')); L,hp,en=lives([(t,u,e,a) for t,m,u,e,a in R['done']],[(t,u,e) for t,m,u,e,a in R['taken']]); n=1646
    al,su=seconds(n,L,hp); d=C.Counter(); dm=C.defaultdict(C.Counter); act=C.defaultdict(set)
    for t,m,u,e,a in R['done']: d[int(t)]+=a; dm[m][int(t)]+=a; act[int(t)].add(m)
    B=[149,219,270,507,635,774,919,1143,1646]
    return dict(s='ref',lv=24,n=n,al=al,su=su,d=d,dm=dm,act=act,B=B,cls=['fight' if al[s] or su[s] else 'walk' for s in range(n)],L=L,hp=hp,en=en)
def party(f,c,n0):
    sx=f['s']; t0=n0[sx][0]; M=[g for g,x in n0['names'].items() if x[-2:]==sx]; q=','.join(map(str,M)); tank=next(g for g in M if n0['names'][g].startswith('Viad'))
    done=[r for r in f['done'] if r[0]>=0]; w=[t for t,_ in f['wipes']]; W3=[]
    for t in w:
        if not W3 or t-W3[-1]>5: W3.append(t)
    end=int(min([2500,done[-1][0]]+([W3[2]+15] if len(W3)>2 else [])))
    L,hp,en=lives([(r[0],r[2],r[3],r[4]) for r in done if r[0]<=end],[(r[0],r[2],r[3]) for r in f['taken'] if r[2] and 0<=r[0]<=end])
    al,su=seconds(end,L,hp); d=C.Counter(); dm=C.defaultdict(C.Counter); act=C.defaultdict(set)
    for r in done: d[int(r[0])]+=r[4]; dm[r[1]][int(r[0])]+=r[4]; act[int(r[0])].add(r[1])
    E=[((t-t0)/1000,g,k,json.loads(p)) for t,g,k,p in c.execute(f"select t,guid,feature||'.'||type,payload from event where run_id=? and guid in ({q}) and t>=? and ((feature='pull' and type in('kill','healer_hold','patrol_wait','prepull','pull')) or feature='gate' or feature='recovery' or feature='boon' or (feature='lead' and type='regroup') or (feature='wipe' and type='wipe')) order by t,id",(RUN,t0))]
    kills={}
    for t,g,k,p in E:
        if k=='pull.kill' and p.get('spawn_id') in ROUTE: kills.setdefault(ROUTE[p['spawn_id']],[]).append(t)
    pd={r:max(v) for r,v in kills.items()}
    e1=[e for e in f['enc'] if e[0]=='The Hoardmonger']; e2=[e for e in f['enc'] if e[0]=='Sentinel of Winter']
    mx=lambda a,b: max([pd[r] for r in range(a,b+1) if r in pd] or [None],key=lambda x:x or 0)
    k1=next((e[2] for e in e1 if e[3]=='kill' or 'kill' in str(e[3])),None); k2=next((e[2] for e in e2 if 'kill' in str(e[3])),None)
    B=[mx(1,9),mx(10,12),e1[0][1] if e1 else None,k1,mx(16,17),mx(18,20),e2[0][1] if e2 else None,k2,end]; last=0; BB=[]
    for i,b in enumerate(B):
        if b is None: b=end if all(x is None for x in B[i:-1]) else last
        b=min(end,max(last,b)); BB.append(b); last=b
    # when pulls 1-9 end after pull 12 begins the order differs: the later block starts where the earlier ended
    def spans(a,z):
        out=[];o=None
        for t,g,k,p in E:
            if o is None and a(k,p): o=t
            elif o is not None and z(k,p): out.append((o,t)); o=None
        if o is not None: out.append((o,end))
        return out
    H=[('wipe',spans(lambda k,p:k=='wipe.wipe' and p.get('result')=='detected',lambda k,p:k=='recovery.resume')),
       ('dead, top-up',spans(lambda k,p:k=='recovery.start',lambda k,p:k=='recovery.resume')),
       ('regroup',spans(lambda k,p:k=='lead.regroup' and p.get('result')=='holding',lambda k,p:k=='lead.regroup' and p.get('result') in('gathered','gave_up'))),
       ('healer',spans(lambda k,p:k=='pull.healer_hold' and p.get('result')=='held',lambda k,p:k=='pull.healer_hold' and p.get('result')!='held')),
       ('prepull',spans(lambda k,p:k=='pull.prepull' and p.get('result')=='started',lambda k,p:k=='pull.prepull' and p.get('result')!='started')),
       ('patrol',spans(lambda k,p:k=='pull.patrol_wait' and p.get('result')=='begin',lambda k,p:k=='pull.patrol_wait' and p.get('result')!='begin'))]
    used=[t for t,g,k,p in E if k=='gate.use' and p.get('result')=='used']
    at={}
    for t,m,x,y in f['pos']:
        if m=='Brew': at[int(t)]=(x,y)
    cls=[]; prev=None
    fight=lambda s: al[s] or su[s]
    for s in range(end):
        cur=at.get(s,prev); k='fight' if fight(s) else next((n for n,S in H if any(a<=s+.5<b for a,b in S)),None)
        if k is None:
            z=s
            while z<end and not fight(z): z+=1
            mv=prev and cur and math.dist(prev,cur)>2
            k=('offering walk' if mv else 'offering stand') if any(s<=t<=z for t in used) else ('walk' if mv else 'stand')
        cls.append(k); prev=cur
    return dict(inst=n0[sx][1],s=sx,lv=f['lv'],n=end,al=al,su=su,d=d,dm=dm,act=act,B=BB,raw=B,cls=cls,L=L,hp=hp,en=en,pd=pd,E=E,wipes=W3,used=used,f=f)
def load():
    global ROUTE
    ROUTE={int(a):int(b) for a,b in (l.split() for l in open(W+'/route.txt'))}
    c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); K={'names':N}
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(RUN,)):
        d=json.loads(p)
        if d['result']=='running' and g in N: K.setdefault(N[g][-2:],(t,d['instance_id']))
    return [party(f,c,K) for f in pickle.load(open(PK,'rb')) if f['s'] in K]
def rng(P,i): return range(int(P['B'][i-1]) if i else 0,int(P['B'][i]))
def block(P,i):
    r=rng(P,i); o=C.Counter(P['cls'][s] for s in r); f=[s for s in r if P['cls'][s]=='fight']; x=dict(sec=len(r),fight=len(f),cls=o)
    x['hp']=sum(P['d'][s] for s in f); x['bin']=C.Counter(); x['bd']=C.Counter()
    for s in f: b=binof(max(1,P['al'][s])); x['bin'][b]+=1; x['bd'][b]+=P['d'][s]
    # tail: seconds with one or two alive after three or more fought in the same fight
    tail=0; peak=0
    for s in r:
        if P['cls'][s]!='fight': peak=0; continue
        peak=max(peak,P['al'][s]); tail+=peak>=3 and P['al'][s]<=2
    x['tail']=tail; x['lone']=sum(P['al'][s]<=2 for s in f)-tail
    mem=lambda s:set().union(*(P['act'].get(k,set()) for k in range(s-1,s+2)))
    x['nobody']=sum(not mem(s) for s in f); x['some']=sum(0<len(mem(s)-{'Resto'})<4 for s in f)
    return x
if __name__=='__main__':
    PS=load(); R=ref(); med=lambda v: st.median(v)
    print('party | '+' | '.join(BL)+' | total   (seconds each block takes; 0 = not reached)')
    for P in PS+[R]: v=[len(rng(P,i)) for i in range(len(BL))]; print(P['s'],P['lv'],'|',' | '.join(map(str,v)),'|',sum(v), P['n'])
    KK=['fight','offering walk','offering stand','walk','stand','healer','regroup','prepull','patrol','dead, top-up','wipe']
    for lv in (20,24):
        A=[P for P in PS if P['lv']==lv]
        for i,bn in enumerate(BL):
            G=[P for P in A if len(rng(P,i))>0 and (i==8 or P['raw'][i] is not None)]
            if not G: print(f'\n+{lv} {bn}: no party finished it'); continue
            G.sort(key=lambda P:len(rng(P,i))); X=[block(P,i) for P in G]; rx=block(R,i)
            print(f"\n+{lv} {bn}: {len(G)} parties; median | best ({G[0]['s']}) | reference")
            row=lambda n,f,fm='{:.0f}': print(f"  {n:<28}"+' | '.join(fm.format(z) for z in (med([f(x) for x in X]),f(X[0]),f(rx))))
            row('seconds',lambda x:x['sec'])
            for k in KK:
                if any(x['cls'][k] for x in X): row('  '+k,lambda x:x['cls'][k])
            row('damage, M',lambda x:x['hp']/1e6); row('damage a second of fight, M',lambda x:x['hp']/max(1,x['fight'])/1e6,'{:.2f}')
            for b,(a,z) in enumerate(BIN): row(f'  s with {a}-{z} alive',lambda x:x['bin'][b])
            for b,(a,z) in enumerate(BIN): row(f'  M/s with {a}-{z} alive',lambda x:x['bd'][b]/max(1,x['bin'][b])/1e6,'{:.2f}')
            row('  tail',lambda x:x['tail']); row('  1-2 alive, no more before',lambda x:x['lone']); row('  nobody deals damage',lambda x:x['nobody']); row('  1-3 of the 4 deal damage',lambda x:x['some'])
