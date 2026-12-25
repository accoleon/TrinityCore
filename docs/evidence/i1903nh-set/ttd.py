"""The creatures alive when a tank leaves for its next pack: health left, rate, time to death from what is known then.
uv run --with click python ttd.py  (the seven +20 logs) ; python3 ttd.py ours  (both archives)"""
import sys,re,math,collections,sqlite3,json
TREE='/home/accoleon/wowmidnight/stacks/active/i1903nh/tree/'
rows={}
for m in re.finditer(r"^\((\d+), (\d+), '[^']*', ([\d.]+), ([\d.]+),",open(TREE+'sql/updates/characters/bots/bots_2_data_bot_gather.sql').read(),re.M):
    e,k,t,o=int(m[1]),int(m[2]),float(m[3]),float(m[4]); b=rows.get(e)
    if not b or abs(k-20)<abs(b[0]-20): rows[e]=(k,t*1.1**(20-k)+o*1.1**(20-k))
TAU=5.0
def quantile(cs,share):
    """cs: (health, rate, weight). The second by which creatures that carry `share` of the damage are dead at their present rates."""
    tot=sum(w for _,_,w in cs) or 1; acc=0
    for d,w in sorted(((h/r if r>0 else math.inf),w) for h,r,w in cs):
        acc+=w
        if acc>=share*tot-1e-9: return d
    return math.inf
def show(tag,t,arr,yd,cs,extra=''):
    print(f"{tag} {t:6.0f} n {len(cs):2d} sum {sum(c[3] for c in cs)/100:4.1f} pct {' '.join(str(round(p)) for p in sorted(c[3] for c in cs))} | t50 {quantile([c[:3] for c in cs],.5):5.1f} t75 {quantile([c[:3] for c in cs],.75):5.1f} t90 {quantile([c[:3] for c in cs],.9):5.1f} max {quantile([c[:3] for c in cs],1):5.1f} pool {sum(c[0] for c in cs)/max(1,sum(c[1] for c in cs)):5.1f} | yd {yd:3.0f} walk {arr:4.1f} s | rule {'go' if len(cs)<=2 or quantile([c[:3] for c in cs],.75)-.45*arr<=(26 if yd<=40 else 13) else 'wait'} (left at arrival {quantile([c[:3] for c in cs],.75)-.45*arr:4.1f}) was {'go' if sum(c[3] for c in cs)/100<=(5 if yd<=40 else 2.5) else 'wait'} {extra}")
def ours(f,run):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:e for i,e in c.execute('select id,entry from unit')}; out=[]
    for inst,st,rt in c.execute('select instance_id,started_ms,route from keystone_run where run_id=? order by route',(run,)).fetchall():
        dead=[(t-st)/1000 for t, in c.execute("select t from event_row where run_id=? and feature='death' and type='died' and instance_id=?",(run,inst))]
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='leftover' and payload like '%\"result\":\"overlap\"%' order by t",(run,inst)).fetchall():
            if t-st>260000: continue
            d=json.loads(p); H=collections.defaultdict(list)
            for ts,u,hp,mx in c.execute('select t,unit,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,t-30000,t+700)): H[u].append((ts,hp,mx))
            fight={u for u, in c.execute('select unit from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)',(run,inst,t,t))}
            cs=[]
            for u in fight:
                s=[x for x in H[u] if x[0]<=t+700]
                if not s or s[-1][1]<=0 or s[-1][2]<1e6: continue
                rate=0; el=0
                for a,b in zip(s,s[1:]):
                    dt=(b[0]-a[0])/1000
                    if dt<=0: continue
                    k=math.exp(-dt/TAU); rate=rate*k+(1-k)*max(0,a[1]-b[1])/dt; el+=dt
                if el: rate/=1-math.exp(-el/TAU)
                cs.append((s[-1][1],rate,rows.get(U[u],(0,1e5))[1],100*s[-1][1]/s[-1][2]))
            if cs: show(f.split('/')[-1][:2]+' '+rt[4:],(t-st)/1000,d['beside_yd']/7,d['beside_yd'],cs,'deaths130 %d'%sum((t-st)/1000<=x<=(t-st)/1000+130 for x in dead))
def logs(runs):
    src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src,globals())
    for r in runs:
        x=ref(r); ev=x.events('DamageDone','Friendlies',-5,None,check=False); tk=sorted(cor.tracks(x)[x.by_role('tank')[0]])
        act=x.actors() if callable(getattr(x,'actors',None)) else (x.actors if hasattr(x,'actors') else {})
        C=collections.defaultdict(list)
        for e in ev:
            if e.get('resourceActor')==2 and e.get('maxHitPoints',0)>1e6: C[(e['targetID'],e.get('targetInstance',0))].append((x.fs(e['timestamp']),e['hitPoints'],e['maxHitPoints'],e['x']/100,e['y']/100,e.get('amount',0)))
        first={k:v[0][0] for k,v in C.items()}; last={k:v[-1][0] for k,v in C.items()}
        def at(t):
            b=[p for p in tk if p[0]<=t]; return b[-1][1:3] if b else tk[0][1:3]
        seen=-99
        for k,t in sorted(first.items(),key=lambda q:q[1]):
            if t-seen<4: seen=t; continue
            seen=t; d=t
            while d>t-25 and math.dist(at(d),at(d-2))>5: d-=.5
            yd=math.dist(at(d),at(t)); cs=[]
            if yd<25: continue
            for u,v in C.items():
                if first[u]>d or last[u]<=d: continue
                s=[q for q in v if q[0]<=d]
                if d-s[-1][0]>25: continue
                nxt=next((q for q in v if q[0]>d),None); hp=s[-1][1]
                el=d-max(first[u],d-30); el=max(el,.5)
                rate=sum(q[5]*math.exp(-(d-q[0])/TAU) for q in s)/TAU/(1-math.exp(-el/TAU))
                e=act.get(u[0],{}).get('gameID',0); cs.append((hp,rate,rows.get(e,(0,1e5))[1],100*hp/s[-1][2]))
            if len(cs)>=1 and sum(c[3] for c in cs)/len(cs)<90:
                ks=set(u for u in C if first[u]<=d<last[u])
                w=lambda a,b: sum(q[5] for u in ks for q in C[u] if a<q[0]<=b)/max(.1,b-a)
                show('log '+r,d,t-d,yd,cs,f"walk pace {w(d,t)/max(1,w(d-8,d)):.2f}")
if __name__=='__main__':
    if sys.argv[1:]==['ours']: ours('/tmp/nh/ne.sqlite',2); ours('/tmp/nh/nd.sqlite',3)
    else: logs(sys.argv[1:])
