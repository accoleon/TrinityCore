"""hunger.py FILE.sqlite...: Starvation Effigies 245567 of the first two gathers (key seconds 0 to 230), both sides: seconds from a Spirit's cast of 1238760 to the party's first damage on the
effigy and to its death, the party's damage to it by member, the stacks of Insatiable Hunger 1238801 the members bear (largest a gather, seconds a member at 1, 2, 3+), the time from the cast
to the second stack."""
from dives import *
EFF=245567;HUN=1238801;HI=230
def extra(K):
    """effigies [(summon second, first damage, death, {member: damage})], stacks {member:[(t, n)]}"""
    p=W+'hun-'+K['label'].replace(' ','_')+'.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    if 'ev' in K:
        c=sqlite3.connect(f"file:{os.environ['VF_WORK']}/{K['label'].split()[0]}.sqlite?mode=ro",uri=True)
        S=K['start'];T=lambda t:(t-S)/1000
        E=[[T(b),None,T(e) if e else None,{},u,mh] for u,b,e,mh in c.execute('select unit,begin_ms,end_ms,max_hp from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? and unit in (select id from unit where entry=?) order by begin_ms',(K['run'],K['instance'],S,S+HI*1000,EFF))]
        for t,g,u,e,sp,am in K['dealt']:
            for x in E:
                if x[4]==u and x[0]-1<=t<=(x[2] or 999)+1: x[1]=min(x[1] or t,t);x[3][g]=x[3].get(g,0)+am
        st=C.defaultdict(list)
        for t,g,sp,wh,n,du,ca in K['aura']:
            if sp==HUN: st[g].append((t,(n or 1) if wh else 0))
    else:
        m=MC();r=m.resolve_ref(K['route'],m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')));A,ab=r.master();fs=r.fs;pl=r.players()
        ent=lambda a:A.get(a,{}).get('gameID') or 0;st=C.defaultdict(list)
        ev=lambda d,h:r.events(d,h,-60,700,check=False)
        for e in ev('Debuffs','Friendlies'):
            if e.get('abilityGameID')==HUN and e.get('targetID') in pl:
                ty=e['type'];st[e['targetID']].append((fs(e['timestamp']),0 if ty=='removedebuff' else e.get('stack') or 1 if ty!='refreshdebuff' else -1))
        U={k for k,(e,n) in K['unit'].items() if e==EFF};E=[]
        gone={f"{e.get('targetID')}.{e.get('targetInstance',0) or 0}":fs(e['timestamp']) for e in ev('Deaths','Enemies') if e['type']=='death' and ent(e.get('targetID'))==EFF}
        sm=sorted(fs(e['timestamp']) for e in ev('Casts','Enemies') if e['type']=='cast' and e['abilityGameID']==1238760)
        for u in U:
            d=[x for x in K['dealt'] if x[2]==u]
            if not d: continue
            a=d[0][0];s=max([x for x in sm if x<=a+.5],default=a);D=C.Counter()
            for x in d: D[x[1]]+=x[5]
            E.append([s,a,gone.get(u),dict(D),u,None])
        E.sort(key=lambda x:x[0]);E=[e for e in E if 0<=e[0]<=HI]
    pickle.dump((E,dict(st),sm if 'ev' not in K else []),open(p,'wb'));return E,dict(st),sm if 'ev' not in K else []
def q(v,f=.5): v=sorted(v);return v[min(len(v)-1,int(f*len(v)))] if v else float('nan')
def level(K):
    E,st,_=extra(K);s=C.Counter();mx=0
    for g in K['members']:
        cur=0;ta=0
        for t,n in sorted(st.get(g,[]),key=lambda x:x[0]):
            if t>HI: break
            s[min(cur,3)]+=t-ta
            if n>=0: cur=n
            ta=t;mx=max(mx,cur)
    return s,mx
def row(n,L):
    life=[];fd=[];tot=0;open_=0;sec=C.Counter();M=[];by=C.Counter();ds=0
    for K in L:
        E,st,_=extra(K);tot+=len(E)
        for e in E:
            if e[1] is not None: fd.append(e[1]-e[0])
            if e[2] is not None: life.append(e[2]-e[0])
            else: open_+=1
            for g,a in e[3].items(): by[K['members'][g][2]+' '+str(SP.get(K['members'][g][1],K['members'][g][1]))]+=a
        s,mx=level(K);M.append(mx)
        for k,v in s.items(): sec[k]+=v/len(L)/5
    T=sum(by.values()) or 1
    print(f"{n}: parties {len(L)}, effigies a party {tot/len(L):.2f} | summon to first damage p25 {q(fd,.25):.1f} median {q(fd):.1f} p75 {q(fd,.75):.1f} | summon to death p25 {q(life,.25):.1f} median {q(life):.1f} p75 {q(life,.75):.1f} p90 {q(life,.9):.1f}, without a death {open_} | seconds a member at 1 stack {sec[1]:.1f}, 2 {sec[2]:.1f}, 3+ {sec[3]:.1f} | most stacks a party "+' '.join(f'{k}:{v}' for k,v in sorted(C.Counter(M).items()))+' | damage '+', '.join(f'{k} {v/T:.0%}' for k,v in by.most_common(5)))
if __name__=='__main__':
    L=[log(r) for r in RUNS if r not in('22759760','27702609')]
    row('logs +18 and above',[K for K in L if K['level']>=18]);row('logs +18 and above with Blood',[K for K in L if K['level']>=18 and any('Blood' in str(m[1]) for m in K['members'].values())]);row('logs below',[K for K in L if K['level']<18])
    for K in L:
        if K['level']>=18:
            E,_,_=extra(K);print('   ',K['label'],K['level'],[(round(e[0]),round(e[1]-e[0],1),e[2] and round(e[2]-e[0],1)) for e in E],'most stacks',level(K)[1])
    for f in sys.argv[1:]:
        k=keys(f);row(pathlib.Path(f).stem,k)
        for K in k:
            E,_,_=extra(K);print('   ',K['label'],[(round(e[0]),e[1] and round(e[1]-e[0],1),e[2] and round(e[2]-e[0],1)) for e in E],'most stacks',level(K)[1],'dead',[round(t) for t,g in K['dead'] if t<HI])
