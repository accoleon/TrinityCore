# 5 s table of a window: damage dealt, taken by ability, Cryo Surge applications and dispels, member health, spread; and the big casts. usage: secs.py log RUN A B | secs.py DB RUNID INST A B
import sys,importlib.util,importlib.machinery,collections as C,pickle,sqlite3,math,json
W='/home/accoleon/wowmidnight/'; argv=sys.argv[:]; sys.argv=['x']
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
def out(a,b,dealt,taken,heal,cryo,disp,pos,casts,who,hpmin):
    for t0 in range(int(a),int(b),5):
        t1=t0+5; tk=C.Counter()
        for t,ab,amt,m in taken:
            if t0<=t<t1: tk[ab]+=amt
        tot=sum(tk.values()); s=' '.join(f"{k[:14]} {v/5e3:.0f}k" for k,v in tk.most_common(5))
        hp=' '.join(f"{who[m][:6]}:{min(v for t,v in hpmin[m] if t0<=t<t1):.0f}" if any(t0<=t<t1 for t,_ in hpmin[m]) else f"{who[m][:6]}:-" for m in who)
        p={m:next(((x,y) for t,x,y in reversed(pos[m]) if t0-3<=t<t1),None) for m in who}
        tank=next((p[m] for m in who if who[m][0]=='*'),None)
        ds=' '.join(f"{math.dist(p[m],tank):.0f}" if p[m] and tank else '-' for m in who if who[m][0]!='*')
        print(f"{t0:4d} out {sum(x for t,x in dealt if t0<=t<t1)/5e6:4.1f}M in {tot/5e3:4.0f}k heal {sum(x for t,x in heal if t0<=t<t1)/5e3:4.0f}k | {s} | cryo +{sum(t0<=t<t1 for t in cryo)} disp {sum(t0<=t<t1 for t in disp)} | hp {hp} | yd {ds}")
        cs=[f"{who[m][:6]}:{n}" for t,m,n in casts if t0<=t<t1]
        if cs: print('        ',', '.join(cs)[:400])
if argv[1]=='log':
    l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
    cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); r=mc.resolve_ref(argv[2],cache); act,ab=r.master(); pl=r.players(); a,b=float(argv[3]),float(argv[4])
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q,q))
    who={i:('*' if p['role']=='tank' else '')+p['spec'].split('-')[1] for i,p in pl.items()}
    ev=lambda k,h='Friendlies':[(r.fs(e['timestamp']),e) for e in r.events(k,h,check=False) if a-3<=r.fs(e['timestamp'])<=b]
    D=[(t,e.get('amount',0)+e.get('absorbed',0)) for t,e in ev('DamageDone')]
    tk=[(t,str(nm(e['abilityGameID'])),e.get('amount',0)+e.get('absorbed',0),e['targetID']) for t,e in ev('DamageTaken') if e.get('targetID') in pl]
    hp=C.defaultdict(list); pos=C.defaultdict(list)
    for t,e in ev('DamageTaken'):
        if e.get('targetID') in pl and e.get('maxHitPoints'): hp[e['targetID']].append((t,100*e['hitPoints']/e['maxHitPoints'])); 
    ca=ev('Casts')
    for t,e in ca:
        if e.get('sourceID') in pl and e.get('x') is not None: pos[e['sourceID']].append((t,e['x']/100,e['y']/100))
    try: H=[(t,e.get('amount',0)+e.get('absorbed',0)) for t,e in ev('Healing')]
    except Exception as x: print('no healing',x); H=[]
    try: cr=[t for t,e in ev('Debuffs') if e['abilityGameID']==1239860 and e['type']=='applydebuff']
    except Exception as x: print('no debuffs'); cr=[]
    try: dp=[t for t,e in ev('Dispels')]
    except Exception as x: print('no dispels'); dp=[]
    n=C.Counter((e['sourceID'],e['abilityGameID']) for _,e in ev('Casts') if e.get('type')=='cast')
    cs=[(t,e['sourceID'],nm(e['abilityGameID'])) for t,e in ca if e.get('sourceID') in who and e.get('type')=='cast' and n[(e['sourceID'],e['abilityGameID'])]<=(b-a)/40+1]
    out(a,b,D,tk,H,cr,dp,pos,cs,who,hp)
else:
    d=sqlite3.connect(f"file:{argv[1]}?mode=ro",uri=True); run,i=int(argv[2]),int(argv[3]); a,b=float(argv[4]),float(argv[5])
    k,st=d.execute("select id,started_ms from keystone_run where run_id=? and instance_id=?",(run,i)).fetchone(); f=lambda t:(t-st)/1000; q=(run,i,st+(a-3)*1000,st+b*1000)
    who={g:('*' if ro=='tank' else '')+sp.split('-')[-1] for g,sp,ro in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(k,))} if 0 else {}
    S={104:'Guardian',257:'Holy',71:'Arms',62:'Arcane',261:'Subtlety',268:'Brewmaster',65:'HolyPal',266:'Demonology',264:'RestoSham',250:'Blood',262:'Elemental',263:'Enhanc',102:'Balance',105:'RestoDru'}
    for g,sp,ro in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(k,)): who[g]=('*' if ro=='tank' else '')+S.get(sp,str(sp))
    import subprocess
    import functools
    W0="run_id=? and instance_id=? and t between ? and ?"
    @functools.cache
    def nm(s):
        if not s: return 'melee'
        return NAMES.get(s,str(s))
    ids={r[0] for r in d.execute(f"select distinct spell from damage_taken where {W0}",q)}|{r[0] for r in d.execute(f"select distinct json_extract(payload,'$.spell') from event_row where {W0} and type in('cast','spell_cast','begin','finished')",q)}
    NAMES={1239871:'Cryo Surge',1296519:'Rumbling Ward',1241464:'Glacial Tomb',1240280:'Pulverize',1265400:'Bloodrush',1309964:'Harsh Winter',1287955:'1287955',124255:'Stagger'}
    D=[(f(t),x or 0) for t,x in d.execute(f"select t,amount from damage_done where {W0}",q)]
    tk=[(f(t),nm(s),(x or 0)+(ab or 0),g) for t,s,x,ab,g in d.execute(f"select t,spell,damage,absorbed,guid from damage_taken where {W0}",q)]
    H=[(f(t),(x or 0)+(ab or 0)) for t,x,ab in d.execute(f"select t,effective,absorbed from heal_done where {W0}",q)]
    hp=C.defaultdict(list); pos=C.defaultdict(list)
    for t,g,x,y,h,m in d.execute(f"select t,guid,x,y,hp,max_hp from member_sample where {W0}",q): pos[g].append((f(t),x/100,y/100)); hp[g].append((f(t),100*h/max(1,m)))
    cr=[f(t) for t, in d.execute(f"select t from member_aura where {W0} and spell=1239860 and what=0",q)]
    dp=[f(t) for t, in d.execute(f"select t from member_aura where {W0} and spell=1239860 and what<>0",q)]
    cs=[]
    R=[(f(t),g,json.loads(p)) for t,g,p in d.execute(f"select t,guid,payload from event_row where {W0} and subsystem='Combat' and feature='cooldown'",q)]
    out(a,b,D,tk,H,cr,dp,pos,cs,who,hp)
