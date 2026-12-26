import sys,importlib.machinery,importlib.util,collections,statistics as st,sqlite3,json
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-compare')
l=importlib.machinery.SourceFileLoader("mpc",'/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
s=importlib.util.spec_from_loader("mpc",l); m=importlib.util.module_from_spec(s); l.exec_module(m)
W={1242974:'salvo',263725:'cc',365362:'surge',451038:'soul',1295942:'pb',1223797:'intuition',36032:'charge'}
def tab(label,evs,casts):
    """evs [(t,spell,stacks after)], casts [(t,spell)]"""
    out=collections.defaultdict(list)
    evs=sorted(evs); i=0; cur=collections.Counter(); prev={}
    casts=sorted(casts); merged=sorted([(t,1,s,k) for t,s,k in evs]+[(t+0.0,0,s,None) for t,s in casts],key=lambda r:(r[0],r[1]))
    seq=[]; last=None
    for t,kind,s,k in merged:
        if kind==1: cur[W[s]]=k
        else:
            ph='soul' if cur['soul'] else 'surge' if cur['surge'] else 'out'
            out[(ph,s)].append((cur['salvo'],cur['cc'],cur['intuition'],last)); last=s
    for ph in ('soul','surge','out'):
        for sp,n in ((44425,'Barrage'),(5143,'Missiles'),(30451,'Blast')):
            r=out.get((ph,sp),[])
            if r:
                sal=[x[0] for x in r]
                b=collections.Counter('0-7' if x<8 else '8-15' if x<16 else '16-19' if x<20 else '20-24' if x<25 else '25+' for x in sal)
                print(f"{label} {ph:5} {n:8} n {len(r):4} salvo median {st.median(sal)} {dict(sorted(b.items()))} cc {dict(sorted(collections.Counter(x[1] for x in r).items()))} after {dict(collections.Counter(x[3] for x in r).most_common(4))}")
for run in ('23320902','24460440','23351536'):
    ref=m.resolve_ref(run,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs"))
    pid=[a for a,p in ref.players().items() if p['spec']=='Mage-Arcane'][0]
    ev=[]
    for e in ref.events('Buffs','Friendlies',check=False):
        if e.get('targetID')!=pid or e.get('abilityGameID') not in W: continue
        ty=e['type']; k={'applybuff':1,'removebuff':0,'refreshbuff':None}.get(ty,e.get('stack'))
        if k is None: continue
        ev.append((ref.fs(e['timestamp']),e['abilityGameID'],k))
    casts=[(t,s) for t,s,_,_ in m.ref_player_casts(ref,None,None,250)[pid] if s in (44425,5143,30451,365350,321507,153626,1295924)]
    tab(run,ev,casts)
db=sqlite3.connect('/tmp/rm/i1903qx-keys.sqlite')
for g,n,s0,e0 in db.execute("select m.guid,m.name,k.started_ms,coalesce(k.ended_ms,9e15) from keystone_member m join keystone_run k on k.id=m.keystone_run where spec=62").fetchall():
    ev=[(t/1000,sp,0 if w==2 else max(1,st_ or 1)) for t,sp,w,st_ in db.execute("select t,spell,what,stacks from member_aura where guid=? and t between ? and ? and spell in (%s)"%','.join(map(str,W)),(g,s0,e0))]
    casts=[]
    for t,p in db.execute("select t,payload from event_row where guid=? and t between ? and ? and type in ('cast_verified','cast_unverified')",(g,s0,e0)):
        d=json.loads(p)
        if d.get('spell') in (44425,5143,30451,365350,321507,153626,1295924) and d.get('why') not in m.NOT_CAST: casts.append(((t-(d.get('read_ms') or 0))/1000-0.02,d['spell']))
    tab(n,ev,casts)
