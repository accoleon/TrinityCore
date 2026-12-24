from common import *
# Each Avatar of Determination fight: the others it is fought with and their health left when it is first hit (sum of the damage each still takes, so
# logs and ours read alike), the same 30 s later, the Avatar's life, the distance from each Glacial Tomb to the Avatar, and the damage tombs take from
# strikes that hit another enemy within 0.1 s (area) against the rest
NAMES={241874:'Frostfang',241872:'Mauler',241876:'Revenant',241911:'Rumbler',250478:'Squall',241808:'Matriarch',241809:'Yearling',241869:'Avatar'}
def read(tag,D,pos,tombs,out):
    # D rows: t, target key, entry, source, spell, amount
    F=defaultdict(lambda:[1e18,0]);H=defaultdict(list)
    for t,k,e,s,sp_,a in D:
        F[k][0]=min(F[k][0],t);F[k][1]=max(F[k][1],t);H[k].append((t,a))
    E={k:e for t,k,e,s,sp_,a in D}
    left=lambda k,t:sum(a for x,a in H[k] if x>t)
    for k,(a,b) in sorted(F.items(),key=lambda z:z[1][0]):
        if E[k]!=241869 or b-a<15: continue
        p=pos(k,a); ridge=p is not None and p[1]>-5420
        o=[q for q in F if q!=k and E[q]!=246591 and E[q] in NAMES and F[q][0]<=a+5 and F[q][1]>a]
        o30=[q for q in F if q!=k and E[q]!=246591 and E[q] in NAMES and F[q][0]<=a+30 and F[q][1]>a+30]
        joined=[q for q in F if q!=k and E[q] in NAMES and a+5<F[q][0]<=b]
        ds=[]
        for x,y,t in tombs:
            if a<=t<=b:
                pp=pos(k,t)
                if pp: ds.append(((pp[0]-x)**2+(pp[1]-y)**2)**.5)
        ar=tt=0; T=defaultdict(set)
        for t,q,e,s,sp_,am in D:
            if a<=t<=b and e!=246591: T[s,sp_].add(round(t,1))
        for t,q,e,s,sp_,am in D:
            if a<=t<=b and e==246591:
                tt+=am
                if any(round(t+d,1) in T[s,sp_] for d in (-.1,0,.1)): ar+=am
        r=dict(tag=tag,ridge=ridge,life=b-a,n=len(o),hp=sum(left(q,a) for q in o)/1e6,n30=len(o30),hp30=sum(left(q,a+30) for q in o30)/1e6,join=len(joined),own=sum(x for _,x in H[k])/1e6,ds=ds,area=ar/tt if tt else None,comp=dict(Counter(NAMES[E[q]] for q in o)),av2=sum(E[q]==241869 and F[q][0]<b and F[q][1]>a for q in F if q!=k))
        out.append(r)
def show(name,out):
    for rg in(False,True):
        v=[r for r in out if r['ridge']==rg]
        if not v: continue
        ds=sorted(x for r in v for x in r['ds']); ar=[r['area'] for r in v if r['area'] is not None]
        m=lambda q:st.median(r[q] for r in v)
        print(f"{name} {'ridge' if rg else 'patrol'}: {len(v)} fights, life {m('life'):.0f} s, others at the first hit {m('n'):.0f} with {m('hp'):.0f}M left, 30 s later {m('n30'):.0f} with {m('hp30'):.0f}M, joined later {m('join'):.0f}, two Avatars at once {sum(r['av2']>0 for r in v)}; tomb to Avatar yd med {st.median(ds) if ds else 0:.0f} p75 {ds[len(ds)*3//4] if ds else 0:.0f}, beyond 8 yd {sum(x>8 for x in ds)/max(1,len(ds)):.2f}; tomb damage by strikes that hit others too {st.median(ar) if ar else 0:.2f}")
if __name__=='__main__':
    al=[]
    for r in REFS:
        R=ref(r); lo,sn,hi,dd=refwin(R); A,_=R.master(); ent=lambda i:A.get(i,{}).get('gameID'); own=R.owner()
        D=[(R.fs(e['timestamp']),(e['targetID'],e.get('targetInstance',0)),ent(e['targetID']),own.get(e.get('sourceID'),e.get('sourceID')),e.get('abilityGameID'),e.get('amount',0)+e.get('absorbed',0)) for e in dd if ent(e.get('targetID')) and sn-1<=R.fs(e['timestamp'])<=hi]
        def pos(k,t):
            p=R.near(f'{k[0]}.{k[1]}',t,4) or R.near(f'{R.by_role("tank")[0]}.0',t,3); return p and (p[2],-p[1])
        tb=[]
        for e in R.events('Debuffs','Friendlies',sn,hi,check=False):
            if e.get('abilityGameID')==1241464 and e['type']=='applydebuff':
                p=R.near(f"{e['targetID']}.0",R.fs(e['timestamp']),2)
                if p: tb.append((p[2],-p[1],R.fs(e['timestamp'])))
        out=[]; read(r,D,pos,tb,out); al+=out
        for x in out: print(r,'ridge' if x['ridge'] else 'patrol','life %.0f'%x['life'],x['comp'],'%.0fM left, 30 s later %d with %.0fM'%(x['hp'],x['n30'],x['hp30']),'joined',x['join'])
    show('six logs',al)
    for n,rn in SETS+[(LIVE,int(a)) for a in sys.argv[1:]]:
        out=[]; rows=[]
        for k in keys(n,rn):
            if not k.snow: continue
            ids=','.join(map(str,k.members))
            D=[(t/1000,u,k.unit(u)[0],g,s,(a or 0)+(ab or 0)) for t,u,g,s,a,ab in k.q(f"select t,target,guid,spell,amount,absorbed from damage_done where run_id=? and instance_id=? and guid in ({ids}) and t between ? and ? order by t",rn,k.inst,k.snow,k.hi+1)]
            tk=[g for g,(nn,ro) in k.members.items() if ro=='tank'][0]
            S=k.q("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t",rn,tk,k.snow,k.hi); 
            import bisect
            ts=[s[0]/1000 for s in S]
            def pos(u,t):
                i=min(bisect.bisect_left(ts,t),len(S)-1); return S and (S[i][1]/100,S[i][2]/100)
            tb=[(x,y,b/1000) for b,x,y in k.q("select min(begin_ms),begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and begin_ms between ? and ? group by c.unit",rn,k.inst,k.snow,k.hi)]
            read(k.suf,D,pos,tb,out)
        if n==LIVE or n=="lq12":
            for x in out:
                if x["ridge"]: print("   ",x["tag"],"ridge life %.0f"%x["life"],x["comp"],"%.0fM left, 30 s later %d with %.0fM"%(x["hp"],x["n30"],x["hp30"]),"joined",x["join"])
        show(n[-6:]+' '+str(rn),out)
