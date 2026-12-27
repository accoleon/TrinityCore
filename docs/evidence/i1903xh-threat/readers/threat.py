"""threat.py [FILE.sqlite...] [--upto SEC] [--stairs]: who strikes a creature when, and whom creatures strike, whole keys, both sides. A gather is a span of blows
between the party and creatures without a pause of 5 s that holds at least 5 creatures; creatures of bosses are left out by their damage taken (a boss alone is no gather).
--first: the gathers begun in the first 230 s; --stairs: the gathers with a Grizzled Warbringer 245146."""
import collections as C,importlib.machinery,importlib.util,json,os,pathlib,pickle,sqlite3,sys
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/';sys.path[:0]=[R+'tools/lib',R+'tools/mplus-compare'];W=os.environ['XH_WORK']+'/pkl/';os.makedirs(W,exist_ok=True)
TAUNT={56222,49576,355,62124,115546,185245,6795,108199};DROP={57934:'Tricks of the Trade',34477:'Misdirection',1856:'Vanish',5384:'Feign Death',58984:'Shadowmeld',110959:'Greater Invisibility',66:'Invisibility',586:'Fade',45438:'Ice Block',642:'Divine Shield',1022:'Blessing of Protection',31224:'Cloak of Shadows'}
SP={65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety',250:'Blood'}
q=lambda v,f=.5:sorted(v)[min(len(v)-1,int(f*len(v)))] if v else float('nan')
def logs():
    out=[]
    l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m);cache=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
    for f in sorted(pathlib.Path(R+'docs/reference/mplus/den-of-nalorakk').glob('*.json')):
        if not f.stem.isdigit() or f.stem in('22759760','27702609') or json.load(open(f))['mythic_level']<18: continue
        p=W+f.stem+'.pkl'
        if os.path.exists(p): out.append(pickle.load(open(p,'rb')));continue
        try: r=m.resolve_ref(f.stem,cache)
        except (Exception,SystemExit) as e: print('left out',f.stem,e,file=sys.stderr);continue
        A,ab=r.master();pl=r.players();ow=r.owner();ent=lambda a:A.get(a,{}).get('gameID') or 0;fs=r.fs
        k=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}";ev=lambda d,h:r.events(d,h,check=False)
        K=dict(label='log '+f.stem,level=r.record['mythic_level'],mem={g:(x['spec'],x['role']) for g,x in pl.items()},name={k2:v.get('name') for k2,v in ((ent(a),A[a]) for a in A)})
        K['dealt']=[(fs(e['timestamp']),ow.get(e['sourceID'],e['sourceID']),k(e,'target'),ent(e.get('targetID')),e['abilityGameID'],(e.get('amount') or 0)+(e.get('absorbed') or 0),e['sourceID'] not in pl) for e in ev('DamageDone','Friendlies') if e['type']=='damage' and ow.get(e.get('sourceID'),e.get('sourceID')) in pl and ent(e.get('targetID'))]
        K['taken']=[(fs(e['timestamp']),e['targetID'],k(e,'source'),ent(e.get('sourceID')),0 if e['abilityGameID']==1 else e['abilityGameID'],(e.get('amount') or 0)+(e.get('absorbed') or 0),e.get('maxHitPoints') or 0) for e in ev('DamageTaken','Friendlies') if e['type']=='damage' and e.get('targetID') in pl and ent(e.get('sourceID'))]
        K['casts']=[(fs(e['timestamp']),e['sourceID'],e['abilityGameID'],e.get('targetID') if e.get('targetID') in pl else k(e,'target')) for e in ev('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in pl]
        K['gone']={k(e,'target'):fs(e['timestamp']) for e in ev('Deaths','Enemies') if e['type']=='death'};K['dead']=[(fs(e['timestamp']),e['targetID']) for e in ev('Deaths','Friendlies') if e['type']=='death' and e.get('targetID') in pl]
        pickle.dump(K,open(p,'wb'));out.append(K)
    return out
def keys(db):
    p=W+pathlib.Path(db).stem+'.pkl'
    if os.path.exists(p) and os.path.getmtime(p)>os.path.getmtime(db): return pickle.load(open(p,'rb'))
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);out=[];unit={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    for kid,rn,ins,s,lv,end in c.execute('select id,run_id,instance_id,started_ms,level,ended_ms from keystone_run order by id').fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))};G=','.join(map(str,M));T=lambda t:(t-s)/1000
        hi=end or c.execute('select max(t) from member_sample where instance_id=? and run_id=?',(ins,rn)).fetchone()[0] or s;a=(rn,s,hi)
        K=dict(label=pathlib.Path(db).stem+' '+next(iter(M.values()))[0][-4:],level=lv,mem={g:(SP.get(x[1],x[1]),x[2]) for g,x in M.items()},name={e:n for e,n in unit.values()})
        K['dealt']=[(T(t),g,tg,unit.get(tg,(0,0))[0],sp or 0,am,bool((fl or 0)&4)) for t,g,tg,sp,am,fl in c.execute(f'select t,guid,target,spell,amount+coalesce(absorbed,0),flags from damage_done where run_id=? and guid in ({G}) and t between ? and ? order by t',a) if tg not in M]
        K['taken']=[(T(t),g,sr,unit.get(sr,(0,0))[0],sp or 0,(rem or 0)+(ab or 0),mh or 0) for t,g,sr,sp,rem,ab,mh in c.execute(f'select t,guid,source,spell,health_removed,absorbed,max_hp from damage_taken where run_id=? and guid in ({G}) and t between ? and ? and source is not null order by t',a)]
        K['casts']=[(T(t),g,(d.get('spell_id') or d.get('spell') or 0),None) for t,g,d in ((t,g,json.loads(x)) for t,g,x in c.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({G}) and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified') order by t",a))]
        K['casts']=[(t,g,int(sp) if str(sp).isdigit() else 0,x) for t,g,sp,x in K['casts']]
        K['gone']={u:T(e) for u,e in c.execute("select unit,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? and end_by in('killed','died','death')",(rn,ins,s,hi)) if e}
        K['dead']=[(T(t),g) for t,g in c.execute(f"select t,guid from event_row where run_id=? and guid in ({G}) and t between ? and ? and feature='death' and type='died'",a)]
        out.append(K)
    pickle.dump(out,open(p,'wb'));return out
def gathers(K,mode):
    T=sorted([(x[0],x[2],x[3]) for x in K['dealt'] if x[5]>0]+[(x[0],x[2],x[3]) for x in K['taken']]);S=[]
    for t,u,e in T:
        if t<0: continue
        if S and t-S[-1][1]<=5: S[-1][1]=t;S[-1][2].setdefault(u,e)
        else: S.append([t,t,{u:e}])
    S=[x for x in S if len(x[2])>=5]
    return [x for x in S if (mode=='all') or (mode=='first' and x[0]<230) or (mode=='stairs' and 245146 in x[2].values())]
def measure(K,mode,O):
    role=lambda g:K['mem'][g][1];tk=next(g for g in K['mem'] if role(g)=='tank')
    for a,b,U in gathers(K,mode):
        O['n']+=1;D=[x for x in K['dealt'] if a<=x[0]<=b and x[5]>0];tot=C.Counter();area=C.Counter()
        for x in D: tot[x[2]]+=x[5];area[(x[1],x[4],round(x[0]*10))]+=1
        O['dur'].append(max([K['gone'][u] for u in U if u in K['gone'] and a<=K['gone'][u]<=b+1],default=b)-a);O['dps'].append(sum(tot.values())/max(1,O['dur'][-1]))
        big={u for u in U if tot[u]>.02*sum(tot.values())};O['crit']+=len(big);F=C.defaultdict(dict);run=C.defaultdict(C.Counter)
        for x in sorted(D,key=lambda x:x[0]):
            t,g,u,e,sp,am,pet=x
            if u in big:
                kind='area' if area[(g,sp,round(t*10))]>=3 else 'one'
                if g not in F[u]:
                    F[u][g]=(t,kind,am/tot[u],run[u][tk]/tot[u],pet)
                run[u][g]+=am
                r=role(g)
                if g!=tk and run[u][g]>0: O['ratio_max'][u,g,a]=0
        for u in big:
            f=F[u];t0=f.get(tk,(None,))[0]
            for g,z in f.items():
                if g==tk: continue
                r=role(g)
                if t0 is None or z[0]<t0: O['before',r]+=1
                if t0 is not None: O['lag',r,z[1]].append(z[0]-t0);O['tankdid',r].append(z[3]);O['first',r].append(z[2])
                O['pairs',r]+=1
            dl=[z[0] for g,z in f.items() if role(g)=='dps']
            if dl and t0 is not None: O['lagfirst'].append(min(dl)-t0)
            if t0 is not None:
                e0=min([x[0] for x in K['taken'] if x[2]==u and a<=x[0]<=b]+[z[0] for z in f.values()]);O['tankafter'].append(t0-e0)
            fr=C.Counter()
            for x in D:
                if x[2]==u: fr[role(x[1]) if t0 is None or x[0]>=t0 else 'pre']+=x[5]
            O['predmg']+=fr['pre'];O['alldmg']+=tot[u]
        # how long after the gather's first tank strike each creature got the tank's first
        ts=sorted(F[u][tk][0] for u in big if tk in F[u])
        if ts: O['tankspread'].append(ts[-1]-ts[0])
        sw=sorted((x for x in K['taken'] if a<=x[0]<=b and x[4]==0),key=lambda x:x[0]);tot_sw=C.Counter(role(x[1]) for x in sw);O['sw_tank']+=tot_sw['tank'];O['sw_healer']+=tot_sw['healer'];O['sw_dps']+=tot_sw['dps']
        O['persw'].append(tot_sw['healer']+tot_sw['dps'])
        ep=[];cur={}
        for t,g,u,e,sp,am,mh in sw:
            c=cur.get(u)
            if c and c['g']==g and t-c['b']<=5: c['b']=t;c['n']+=1;c['dm']+=am/(mh or 1e6)
            else: cur[u]=dict(g=g,u=u,a=t,b=t,n=1,dm=am/(mh or 1e6),e=e);ep.append(cur[u])
        nxt=C.defaultdict(list)
        for x in ep: nxt[x['u']].append(x)
        for x in ep:
            if role(x['g'])=='tank': continue
            O['ep']+=1;O['ep_n'].append(x['n']);O['ep_dm'].append(x['dm']);z=nxt[x['u']];i=z.index(x);n=z[i+1] if i+1<len(z) else None;end=n['a'] if n else K['gone'].get(x['u'],b);O['ep_s'].append(min(end,b)-x['a']);O['ep_who'][K['mem'][x['g']][0]]+=1;O['ep_e'][K['name'].get(x['e'])]+=1
            pre=[c for c in K['casts'] if c[1]==x['g'] and x['a']-.5<=c[0]<=end+.2 and c[2] in DROP];ta=[c for c in K['casts'] if c[1]==tk and x['a']-1<=c[0]<=end+.2 and c[2] in TAUNT]
            O['ep_end'][('back to the tank' if n and role(n['g'])=='tank' else 'to another member' if n else 'creature died' if x['u'] in K['gone'] else 'member died' if any(g==x['g'] and x['a']<=t<=b for t,g in K['dead']) else 'no more swing')+(', taunt' if ta else '')+(', '+DROP[pre[0][2]] if pre else '')]+=1
            f=F.get(x['u'],{}).get(x['g']);tf=F.get(x['u'],{}).get(tk);O['ep_why']['the tank had not struck it' if tf is None or tf[0]>x['a'] else 'the member had not struck it' if f is None or f[0]>x['a'] else 'out-threatened']+=1
        for g in K['mem']:
            if role(g)!='dps': continue
            cs=sorted(c[0] for c in K['casts'] if c[1]==g and a<=c[0]<=b);O['dealer']+=1
            # seconds beyond 2 s between two of its strikes of any kind
            st=sorted({round(x[0],1) for x in D if x[1]==g and not x[6]});O['idle']+=sum(max(0,y-x-2) for x,y in zip([a]+st,st+[b]));O['cpm'].append(60*len(cs)/max(1,b-a))
            for c in K['casts']:
                if c[1]==g and a<=c[0]<=b and c[2] in DROP: O['drops'][K['mem'][g][0]+' '+DROP[c[2]]]+=1
        O['dead']+=sum(1 for t,g in K['dead'] if a<=t<=b+3)
class Out(dict):
    def __missing__(s,k):
        s[k]=v=C.Counter() if k in('ep_end','ep_who','ep_e','ep_why','drops','ratio_max') else [] if k in('dur','dps','persw','ep_n','ep_dm','ep_s','tankspread','tankafter','lagfirst','cpm') or (isinstance(k,tuple) and k[0] in('lag','tankdid','first')) else 0;return v
def row(n,L,mode):
    O=Out()
    for K in L: measure(K,mode,O)
    N=max(1,O['n']);f=lambda v:f"{q(v,.1):.1f}/{q(v):.1f}/{q(v,.9):.1f}"
    print(f"== {n} [{mode}]: {len(L)} keys, gathers {O['n']}, creatures a gather {O['crit']/N:.1f} | first blow to last death {q(O['dur']):.0f} s (p25 {q(O['dur'],.25):.0f}, p75 {q(O['dur'],.75):.0f}), party damage/s {q(O['dps'])/1e6:.2f} M | deaths {O['dead']}")
    print(f"   the tank's first strike after the creature's first blow either way, s p10/50/90 {f(O['tankafter'])}; between its first strikes on the first and the last creature of the gather {f(O['tankspread'])}")
    print(f"   first dealer's strike on a creature after the tank's first {f(O['lagfirst'])}; each dealer's: area {f(O['lag','dps','area'])} ({len(O['lag','dps','area'])}), single {f(O['lag','dps','one'])} ({len(O['lag','dps','one'])}); healer area {f(O['lag','healer','area'])}, single {f(O['lag','healer','one'])}")
    print(f"   dealers first on a creature before the tank {O['before','dps']/max(1,O['pairs','dps']):.0%}, healer {O['before','healer']/max(1,O['pairs','healer']):.0%}; party damage on creatures before the tank's first strike {O['predmg']/max(1,O['alldmg']):.1%}; tank's damage on the creature by a dealer's first strike, percent of the creature's health p10/50/90 {'/'.join(f'{q(O["tankdid","dps"],x):.2%}' for x in(.1,.5,.9))}; the dealer's first strike {'/'.join(f'{q(O["first","dps"],x):.2%}' for x in(.1,.5,.9))}")
    print(f"   swings a gather: tank {O['sw_tank']/N:.1f} healer {O['sw_healer']/N:.2f} dealers {O['sw_dps']/N:.2f}; gathers with none on another member {sum(x==0 for x in O['persw'])/N:.0%} | times a creature turned on another member a gather {O['ep']/N:.2f}, s each {f(O['ep_s'])}, sum a gather {sum(O['ep_s'])/N:.1f} s, swings each {f(O['ep_n'])}, damage in maximum healths {f(O['ep_dm'])}")
    print('   ended:',', '.join(f'{k} {v/N:.2f}' for k,v in O['ep_end'].most_common(9)),'| why:',', '.join(f'{k} {v/N:.2f}' for k,v in O['ep_why'].most_common()));print('   at',', '.join(f'{k} {v/N:.2f}' for k,v in O['ep_who'].most_common(8)),'| by',', '.join(f'{k} {v/N:.2f}' for k,v in O['ep_e'].most_common(8)))
    print(f"   a dealer's seconds beyond 2 s without a strike of its own, a gather {O['idle']/max(1,O['dealer']):.1f}; casts a minute {q(O['cpm']):.0f} | drops a gather:",', '.join(f'{k} {v/N:.2f}' for k,v in O['drops'].most_common(10)))
if __name__=='__main__':
    F=[a for a in sys.argv[1:] if not a.startswith('--')];L=logs();S=[('logs +18 and above',L),('logs +20 to +22',[K for K in L if 20<=K['level']<=22])]+[(pathlib.Path(f).stem,keys(f)) for f in F]
    for mode in('first','stairs','all'):
        for n,l in S: row(n,l,mode)
